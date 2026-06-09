/*
 * Copyright 2025, Sirius Contributors.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "gpu_context.hpp"
#include "duckdb/execution/operator/set/physical_recursive_cte.hpp"
#include "duckdb/execution/operator/helper/physical_result_collector.hpp"
#include "config.hpp"
#include "fallback.hpp"
#include "gpu_physical_operator.hpp"
#include "operator/gpu_physical_result_collector.hpp"
#include "operator/gpu_physical_hash_join.hpp"
#include "duckdb/parallel/thread_context.hpp"
#include "duckdb/execution/execution_context.hpp"
#include "operator/gpu_physical_table_scan.hpp"
#include "log/logging.hpp"
#include <iostream>
#include <stdio.h>

#include "probe.hpp" // POTATO
#include "known_operators.hpp" // POTATO
#include "scheduler.hpp" // POTATO
#include "throttling_config.hpp" // POTATO

namespace duckdb {

void
GPUExecutor::Reset() {
	// lock_guard<mutex> elock(executor_lock);
	gpu_physical_plan = nullptr;
	// cancelled = false;
	gpu_owned_plan.reset();
	// root_executor.reset();
	root_pipelines.clear();
	root_pipeline_idx = 0;
	completed_pipelines = 0;
	total_pipelines = 0;
	// error_manager.Reset();
	pipelines.clear();
	// events.clear();
	// to_be_rescheduled_tasks.clear();
	// execution_result = PendingExecutionResult::RESULT_NOT_READY;
}

void GPUExecutor::Initialize(unique_ptr<GPUPhysicalOperator> plan) {
	SIRIUS_LOG_DEBUG("Initializing GPUExecutor");
	Reset();
	gpu_owned_plan = std::move(plan);
	InitializeInternal(*gpu_owned_plan);
}

size_t GetGPUColumnTypeSize(GPUColumnType t) {
	switch (t.id()) {
        case GPUColumnTypeId::INT16:
            return sizeof(int16_t);
        case GPUColumnTypeId::INT32:
        case GPUColumnTypeId::DATE:
            return sizeof(int);
        case GPUColumnTypeId::INT64:
        case GPUColumnTypeId::TIMESTAMP_SEC:
        case GPUColumnTypeId::TIMESTAMP_MS:
        case GPUColumnTypeId::TIMESTAMP_US:
        case GPUColumnTypeId::TIMESTAMP_NS:
            return sizeof(int64_t);
        case GPUColumnTypeId::INT128:
            return sizeof(__uint128_t);
        case GPUColumnTypeId::FLOAT32:
            return sizeof(float);
        case GPUColumnTypeId::FLOAT64:
            return sizeof(double);
        case GPUColumnTypeId::BOOLEAN:
            return sizeof(uint8_t);
        case GPUColumnTypeId::VARCHAR:
            return 128;
        case GPUColumnTypeId::DECIMAL: {
            GPUDecimalTypeInfo* decimal_type_info = t.GetDecimalTypeInfo();
            if (decimal_type_info == nullptr) {
                throw InternalException("`decimal_type_info` not set for DECIMAL type in `getColumnTypeSize`");
            }
            return decimal_type_info->GetDecimalTypeSize();
        }
        default:
            throw duckdb::InternalException("Unsupported sirius column type in `getColumnTypeSize()`: %d",
                                            static_cast<int>(t.id()));
    }
}

size_t GetLogicalTypeSize(LogicalType t) {
	GPUColumnType gpu_t = convertLogicalTypeToColumnType(t);
	return GetGPUColumnTypeSize(gpu_t);
}

size_t GetOperatorEstimatedOutputSize(GPUPhysicalOperator& op) {
	size_t total_size = 0;
	for (int i = 0; i < op.types.size(); i++) {
		LogicalType t = op.types[i];
		total_size += GetLogicalTypeSize(t);
	}
	return total_size;
}

// uint64_t GetTableScanMemcpySize(GPUPhysicalTableScan& op) {

// }

// uint64_t GetTableScanCachedSize(GPUPhysicalTableScan& op) {

// }

enum OperatorCategory {
	GET_DATA_DUCKDB,
	GET_DATA,
	INTERMEDIATE,
	SINK,
};

void SetThrottlingPlanStart(GPUPhysicalOperator& op, OperatorCategory cat, std::shared_ptr<Controller> ctrl) {
	if (cat == OperatorCategory::GET_DATA_DUCKDB) {
		op.set_pre_get_data_duckdb(ctrl);
	} else if (cat == OperatorCategory::GET_DATA) {
		op.set_pre_get_data(ctrl);
	} else if (cat == OperatorCategory::INTERMEDIATE) {
		op.set_pre_execute(ctrl);
	} else {
		op.set_pre_sink(ctrl);
	}
}

void SetThrottlingPlanStop(GPUPhysicalOperator& op, OperatorCategory cat, std::shared_ptr<Controller> ctrl) {
	if (cat == OperatorCategory::GET_DATA_DUCKDB) {
		op.set_post_get_data_duckdb(ctrl);
	} else if (cat == OperatorCategory::GET_DATA) {
		op.set_post_get_data(ctrl);
	} else if (cat == OperatorCategory::INTERMEDIATE) {
		op.set_post_execute(ctrl);
	} else {
		op.set_post_sink(ctrl);
	}
}

uint64_t GetComputeModeScalingFactor(ComputeMode::Mode m) {
	switch (m) {
		case ComputeMode::PCIE_BOUND: return 8;
		case ComputeMode::MEMORY_BOUND: return 1;
		case ComputeMode::BALANCED: return 2;
		case ComputeMode::COMPUTE_BOUND: return 4;
		default: return 1;
	}
	return 1;
}

void MakeThrottlingPlan(std::vector<std::pair<GPUPhysicalOperator&,OperatorCategory>> operators, int start_idx, int end_idx, ClientContext& context) {
	std::cout << "MakeThrottlingPlan: Making plan for range " << start_idx << "-" << end_idx << std::endl;
	int plan_id = 0;
	uint64_t input_size_bytes = 0;
	uint64_t memcpy_size_bytes = 0; // TODO
	uint64_t cached_size_bytes = 0; // TODO
	uint64_t operator_total_output_size_bytes = 0;
	uint64_t output_size_bytes = 0;
	std::shared_ptr<ComputeMode> cm;

	for (int i = start_idx; i < end_idx; i++) {
		// TODO If we start from a non-source operator, we should include the data already in the pipeline as well
		GPUPhysicalOperator& op = operators[i].first;
		OperatorCategory cat = operators[i].second;
		if (op.type == PhysicalOperatorType::TABLE_SCAN) {
			auto &table_scan = op.Cast<GPUPhysicalTableScan>();
			input_size_bytes += table_scan.EstimateScanInputSize(context);
		}
		std::shared_ptr<ComputeMode> op_cm;
		if (cat == OperatorCategory::GET_DATA_DUCKDB) {
			op_cm = KnownOperators::get_operator_compute_mode(op.GetName() + "+GetDataDuckDB");
		} else if (cat == OperatorCategory::GET_DATA) {
			op_cm = KnownOperators::get_operator_compute_mode(op.GetName() + "+GetData");
		} else if (cat == OperatorCategory::SINK) {
			op_cm = KnownOperators::get_operator_compute_mode(op.GetName() + "+Sink");
		} else {
			op_cm = KnownOperators::get_operator_compute_mode(op.GetName());
		}
		operator_total_output_size_bytes += GetOperatorEstimatedOutputSize(op) * op.estimated_cardinality * GetComputeModeScalingFactor(op_cm->get_mode());
		if (!cm) {
			cm = op_cm;
		} else if (cm->get_frequency() < op_cm->get_frequency()) {
			cm = op_cm;
		}
	}
	uint64_t min_memcpy_size = 1ULL << 30; // Minimum 1GB, TODO Maybe base this off of the Pcie bandwidth, already computed under throttling/include/throttling_utils.hpp
	uint64_t min_operator_total_output_size_bytes = 1UL << 34; // 16GB
	std::cout << "MakeThrottlingPlan: Plan has input of " << input_size_bytes << "B, min required " << min_memcpy_size << "B" << std::endl;
	std::cout << "MakeThrottlingPlan: Plan has total output of " << operator_total_output_size_bytes << "B, min required " << min_operator_total_output_size_bytes << "B" << std::endl;
	if ((ThrottlingConfig::get().default_frequency == 0 || (cm.get() != nullptr && cm->get_frequency() < ThrottlingConfig::get().default_frequency)) && (input_size_bytes > min_memcpy_size || operator_total_output_size_bytes > min_operator_total_output_size_bytes)) {
		std::cout << "MakeThrottlingPlan: Making throttling plan with compute mode " << cm->get_name() << std::endl;
		std::shared_ptr<Controller> ctrl = std::make_shared<ComputeModeController>(cm->get_name(), *(cm.get()));
		SetThrottlingPlanStart(operators[start_idx].first, operators[start_idx].second, ctrl);
		SetThrottlingPlanStop(operators[end_idx - 1].first, operators[end_idx - 1].second, ctrl);
	}
}

void GPUExecutor::ThrottlingPlan() {
	std::vector<std::pair<GPUPhysicalOperator&, OperatorCategory>> operators;
	for (int pipeline_idx = 0; pipeline_idx < scheduled.size(); pipeline_idx++) {
		shared_ptr<GPUPipeline> pipeline = scheduled[pipeline_idx];
		if (pipeline->source.get()) {
			if (pipeline->source.get()->type == PhysicalOperatorType::TABLE_SCAN) {
				operators.push_back({*(pipeline->source.get()), OperatorCategory::GET_DATA_DUCKDB});
			}
			operators.push_back({*(pipeline->source.get()), OperatorCategory::GET_DATA});
		}

		for (int i = 0; i < pipeline->operators.size(); i++) {
			operators.push_back({pipeline->operators[i], OperatorCategory::INTERMEDIATE});
		}

		if (pipeline->sink.get()) {
			operators.push_back({*(pipeline->sink.get()), OperatorCategory::SINK});
		}
	}

	std::cout << "ThrottlingPlan: found " << operators.size() << " operators" << std::endl;
	int start_idx = 0;
	while (start_idx < operators.size()) {
		int end_idx = start_idx;
		while (end_idx < operators.size()) {
			GPUPhysicalOperator& op = operators[end_idx].first;
			OperatorCategory cat = operators[end_idx].second;
			ComputeMode::Mode op_mode;
			if (cat == OperatorCategory::GET_DATA_DUCKDB) {
				op_mode = KnownOperators::get_operator_mode(op.GetName() + "+GetDataDuckDB");
			} else if (cat == OperatorCategory::GET_DATA) {
				op_mode = KnownOperators::get_operator_mode(op.GetName() + "+GetData");
			} else if (cat == OperatorCategory::SINK) {
				op_mode = KnownOperators::get_operator_mode(op.GetName() + "+Sink");
			} else {
				op_mode = KnownOperators::get_operator_mode(op.GetName());
			}
			if (op_mode == ComputeMode::COMPUTE_BOUND || op_mode == ComputeMode::UNKNOWN) {
				break;
			}
			end_idx++;
		}
		MakeThrottlingPlan(operators, start_idx, end_idx, context);
		start_idx = end_idx + 1;
	}
}

void GPUExecutor::Execute() {
	// Check if we should fall back to duckdb execution.
	if (Config::ENABLE_FALLBACK_CHECK) {
		FallbackChecker fallback_checker(scheduled);
		fallback_checker.Check();
	}

	// Execution starts here.
	int initial_idx = 0;

	if (ThrottlingConfig::get().enable_throttling_plan) {
		ThrottlingPlan();
	}

	SIRIUS_LOG_DEBUG("Total meta pipelines {}", scheduled.size());

	for (int pipeline_idx = 0; pipeline_idx < scheduled.size(); pipeline_idx++) {
		auto pipeline = scheduled[pipeline_idx];
		SIRIUS_LOG_DEBUG("Executing pipeline {}", pipeline_idx);

		// TODO: This is temporary solution
		// if (pipeline->source->type == PhysicalOperatorType::HASH_JOIN || pipeline->source->type == PhysicalOperatorType::RESULT_COLLECTOR) {
		// 	continue;
		// }

		vector<shared_ptr<GPUIntermediateRelation>> intermediate_relations;
		shared_ptr<GPUIntermediateRelation> final_relation;
		// vector<unique_ptr<OperatorState>> intermediate_states;
		intermediate_relations.reserve(pipeline->operators.size());
		// intermediate_states.reserve(pipeline->operators.size());

		// SIRIUS_LOG_DEBUG("Executing pipeline op size {}", pipeline->operators.size());
		for (idx_t i = 0; i < pipeline->operators.size(); i++) {
			auto &prev_operator = i == 0 ? *(pipeline->source) : pipeline->operators[i - 1].get();
			auto &current_operator = pipeline->operators[i].get();

			// auto chunk = make_uniq<DataChunk>();
			// chunk->Initialize(Allocator::Get(context.client), prev_operator.GetTypes());
			shared_ptr<GPUIntermediateRelation> inter_rel = make_shared_ptr<GPUIntermediateRelation>(prev_operator.GetTypes().size());
			intermediate_relations.push_back(std::move(inter_rel));

			// auto op_state = current_operator.GetOperatorState(context);
			// intermediate_states.push_back(std::move(op_state));

			// if (current_operator.IsSink() && current_operator.sink_state->state == SinkFinalizeType::NO_OUTPUT_POSSIBLE) {
			// 	// one of the operators has already figured out no output is possible
			// 	// we can skip executing the pipeline
			// 	FinishProcessing();
			// }
		}
		// InitializeChunk(final_chunk);
		auto &last_op = pipeline->operators.empty() ? *pipeline->source : pipeline->operators.back().get();
		final_relation = make_shared_ptr<GPUIntermediateRelation>(last_op.GetTypes().size());

		// auto thread_context = ThreadContext(context);
		// auto exec_context = GPUExecutionContext(context, thread_context, pipeline.get());

		// pipeline->Reset();
		// auto prop = pipeline->executor.context.GetClientProperties();
		// SIRIUS_LOG_DEBUG("Properties: {}", prop.time_zone);
		auto is_empty = pipeline->operators.empty();
		auto &source_relation = is_empty ? final_relation : intermediate_relations[0];
		// auto source_result = FetchFromSource(source_chunk);

		// StartOperator(*pipeline.source);
		// auto interrupt_state = InterruptState();
		// auto local_source_state = pipeline.source->GetLocalSourceState(exec_context, *pipeline.source_state);
		// OperatorSourceInput source_input = {*pipeline.source_state, *local_source_state, interrupt_state};
		// pipeline->source->GetData(exec_context, source_relation, source_input);
		auto source_type = pipeline->source.get()->type;
		SIRIUS_LOG_DEBUG("pipeline source type {}", PhysicalOperatorToString(source_type));
		if (source_type == PhysicalOperatorType::TABLE_SCAN) {
			// initialize pipeline
			Pipeline duckdb_pipeline(*executor);
			ThreadContext thread_context(context);
			ExecutionContext exec_context(context, thread_context, &duckdb_pipeline);
			auto &table_scan = pipeline->source->Cast<GPUPhysicalTableScan>();
			table_scan.pre_get_data_duckdb->start();
			std::shared_ptr<Probe> probe1 = ProbeWriter::newProbe(
				gpu_context.gpu_active_query->query, 
				pipeline->source->GetName() + "+GetDataDuckDB", 
				std::to_string(GetOperatorEstimatedOutputSize(*pipeline->source.get()) * pipeline->source->estimated_cardinality),
				FrequencyScheduler::get_default().get_frequency()
			); // POTATO
			probe1->start(); // POTATO
			table_scan.GetDataDuckDB(exec_context);
			table_scan.post_get_data_duckdb->stop();
			probe1->stop(); // POTATO
		}
		pipeline->source->pre_get_data->start();
		std::shared_ptr<Probe> probe2 = ProbeWriter::newProbe(
			gpu_context.gpu_active_query->query, 
			pipeline->source->GetName() + "+GetData", 
			std::to_string(GetOperatorEstimatedOutputSize(*pipeline->source.get()) * pipeline->source->estimated_cardinality),
			FrequencyScheduler::get_default().get_frequency()
		); // POTATO
		probe2->start(); // POTATO
		pipeline->source->GetData(*source_relation);
		pipeline->source->post_get_data->stop();
		// std::cout << pipeline->source->GetName() + "+GetData" << " " << pipeline->source->estimated_cardinality << " " << source_relation->columns[0]->column_length << std::endl;
		probe2->stop(); // POTATO
		// SIRIUS_LOG_DEBUG("source relation size {}", source_relation->columns.size());
		// for (auto col : source_relation->columns) {
		// 	SIRIUS_LOG_DEBUG("source relation column size {} column name {}", col->column_length, col->name);
		// }
		// EndOperator(*pipeline.source, &result);

		//call source
		// SIRIUS_LOG_DEBUG("{}", pipeline->source.get()->GetName());
		for (int current_idx = 1; current_idx <= pipeline->operators.size(); current_idx++) {
			auto op = pipeline->operators[current_idx-1];
			auto op_type = op.get().type;
			SIRIUS_LOG_DEBUG("pipeline operator type {}", PhysicalOperatorToString(op_type));
			// SIRIUS_LOG_DEBUG("{}", op.get().GetName());
			//call operator

			auto current_intermediate = current_idx;
			auto &current_relation =
				current_intermediate >= intermediate_relations.size() ? final_relation : intermediate_relations[current_intermediate];
			// current_chunk.Reset();

			auto &prev_relation =
			    current_intermediate == initial_idx + 1 ? source_relation : intermediate_relations[current_intermediate - 1];
			auto operator_idx = current_idx - 1;
			auto &current_operator = pipeline->operators[operator_idx];

			// auto op_state = current_operator.GetOperatorState(context);
			// intermediate_states.push_back(std::move(op_state));

			// StartOperator(current_operator);
			// auto result = current_operator.get().Execute(exec_context, prev_relation, current_relation, *current_operator.op_state,
			//                                        *intermediate_states[current_intermediate - 1]);

			current_operator.get().pre_execute->start();
			std::shared_ptr<Probe> probe3 = ProbeWriter::newProbe(
				gpu_context.gpu_active_query->query, 
				current_operator.get().GetName(), 
				std::to_string(GetOperatorEstimatedOutputSize(current_operator.get()) * current_operator.get().estimated_cardinality), 
				FrequencyScheduler::get_default().get_frequency()
			); // POTATO
			probe3->start(); // POTATO
			auto result = current_operator.get().Execute(*prev_relation, *current_relation);
			current_operator.get().post_execute->stop();
			probe3->stop(); // POTATO
			size_t cur_card = current_relation->columns[0]->column_length; // POTATO
			SIRIUS_LOG_DEBUG("GPUExecutor::Execute(): Op estimated cardinality({}) and real({})", current_operator.get().estimated_cardinality, cur_card); // POTATO
			// std::cout << current_operator.get().GetName() << " " << current_operator.get().estimated_cardinality << " " << prev_relation->columns[0]->column_length << " " << current_relation->columns[0]->column_length << " " << current_relation->columns[0]->data_wrapper.size << std::endl; // POTATO
			// EndOperator(current_operator, &current_chunk);
		}
		if (pipeline->sink) {
			auto sink_type = pipeline->sink.get()->type;
			SIRIUS_LOG_DEBUG("pipeline sink type {}", PhysicalOperatorToString(sink_type));
			// SIRIUS_LOG_DEBUG("{}", pipeline->sink.get()->GetName());
			//call sink
			auto &sink_relation = final_relation;
			// SIRIUS_LOG_DEBUG("sink relation size {}", final_relation->columns.size());
			// int i = 0;
			// for (auto col : final_relation->columns) {
			// 	if (col == nullptr) SIRIUS_LOG_DEBUG("{}", i);
			// 	i++;
			// 	// SIRIUS_LOG_DEBUG("sink relation column size {}", col->column_length);
			// }
			// auto interrupt_state = InterruptState();
			// auto local_sink_state = pipeline->sink->GetLocalSinkState(exec_context);
			// OperatorSinkInput sink_input {*pipeline->sink->sink_state, *local_sink_state, interrupt_state};
			// pipeline->sink->Sink(exec_context, *sink_relation, sink_input);
			
			pipeline->sink->pre_sink->start();
			std::shared_ptr<Probe> probe4 = ProbeWriter::newProbe(
				gpu_context.gpu_active_query->query, 
				pipeline->sink->GetName() + "+Sink", 
				std::to_string(GetOperatorEstimatedOutputSize(*pipeline->sink.get()) * pipeline->sink->estimated_cardinality),
				FrequencyScheduler::get_default().get_frequency()
			); // POTATO
			probe4->start(); // POTATO
			pipeline->sink->Sink(*sink_relation);
			pipeline->sink->post_sink->stop();
			// std::cout << pipeline->sink->GetName() + "+Sink" << " " << pipeline->source->estimated_cardinality << " " << sink_relation->columns[0]->column_length << std::endl;
			probe4->stop(); // POTATO
		}
	}
}

void GPUExecutor::InitializeInternal(GPUPhysicalOperator &plan) {

	// auto &scheduler = TaskScheduler::GetScheduler(context);
	{
		// lock_guard<mutex> elock(executor_lock);
		gpu_physical_plan = &plan;

		// this->profiler = ClientData::Get(context).profiler;
		// profiler->Initialize(plan);
		// this->producer = scheduler.CreateProducer();

		// build and ready the pipelines
		GPUPipelineBuildState state;
		auto root_pipeline = make_shared_ptr<GPUMetaPipeline>(*this, state, nullptr);
		root_pipeline->Build(*gpu_physical_plan);
		root_pipeline->Ready();

		// ready recursive cte pipelines too
		// TODO: SUPPORT RECURSIVE CTE FOR GPU
		// for (auto &rec_cte_ref : recursive_ctes) {
		// 	auto &rec_cte = rec_cte_ref.get().Cast<PhysicalRecursiveCTE>();
		// 	// rec_cte.recursive_meta_pipeline->Ready();
		// }

		// set root pipelines, i.e., all pipelines that end in the final sink
		root_pipeline->GetPipelines(root_pipelines, false);
		root_pipeline_idx = 0;

		// collect all meta-pipelines from the root pipeline
		vector<shared_ptr<GPUMetaPipeline>> to_schedule;
		root_pipeline->GetMetaPipelines(to_schedule, true, true);

		// number of 'PipelineCompleteEvent's is equal to the number of meta pipelines, so we have to set it here
		total_pipelines = to_schedule.size();

		SIRIUS_LOG_DEBUG("Total meta pipelines {}", to_schedule.size());
		int schedule_count = 0;
		int meta = 0;
		while (schedule_count < to_schedule.size()) {
			vector<shared_ptr<GPUMetaPipeline>> children;
			to_schedule[to_schedule.size() - 1 - meta]->GetMetaPipelines(children, false, true);
			auto base_pipeline = to_schedule[to_schedule.size() - 1 - meta]->GetBasePipeline();
			bool should_schedule = true;

			//already scheduled
			if (find(scheduled.begin(), scheduled.end(), base_pipeline) != scheduled.end()) {
				should_schedule = false;
			} else {
				//check if all children are scheduled
				for (auto &child : children) {
					if (find(scheduled.begin(), scheduled.end(), child->GetBasePipeline()) == scheduled.end()) {
						should_schedule = false;
						break;
					}
				}
				//check if all dependencies are scheduled
				for (int dep = 0; dep < base_pipeline->dependencies.size(); dep++) {
					if (find(scheduled.begin(), scheduled.end(), base_pipeline->dependencies[dep]) == scheduled.end()) {
						should_schedule = false;
						break;
					}
				}
			}
			if (should_schedule) {
				vector<shared_ptr<GPUPipeline>> pipeline_inside;
				to_schedule[to_schedule.size() - 1 - meta]->GetPipelines(pipeline_inside, false);
				for (int pipeline_idx = 0; pipeline_idx < pipeline_inside.size(); pipeline_idx++) {
					auto &pipeline = pipeline_inside[pipeline_idx];
					if (pipeline_inside[pipeline_idx]->source->type == PhysicalOperatorType::HASH_JOIN) {
						auto& temp = pipeline_inside[pipeline_idx]->source.get()->Cast<GPUPhysicalHashJoin>();
						if (temp.join_type == JoinType::RIGHT || temp.join_type == JoinType::RIGHT_SEMI || temp.join_type == JoinType::RIGHT_ANTI) {
							scheduled.push_back(pipeline);
						}
					} else {
						scheduled.push_back(pipeline);
					}
				}
				// scheduled.push_back(base_pipeline);
				schedule_count++;
			}
			meta = (meta + 1) % to_schedule.size();
		}

		// collect all pipelines from the root pipelines (recursively) for the progress bar and verify them
		root_pipeline->GetPipelines(pipelines, true);
		SIRIUS_LOG_DEBUG("total_pipelines = {}", pipelines.size());

		// finally, verify and schedule
		// VerifyPipelines();
		// ScheduleEvents(to_schedule);
	}
}

void
GPUExecutor::CancelTasks() {
		pipelines.clear();
		root_pipelines.clear();
}

shared_ptr<GPUPipeline>
GPUExecutor::CreateChildPipeline(GPUPipeline &current, GPUPhysicalOperator &op) {
    D_ASSERT(!current.operators.empty());
    D_ASSERT(op.IsSource());
    // found another operator that is a source, schedule a child pipeline
    // 'op' is the source, and the sink is the same
    auto child_pipeline = make_shared_ptr<GPUPipeline>(*this);
    child_pipeline->sink = current.sink;
    child_pipeline->source = &op;

    // the child pipeline has the same operators up until 'op'
    for (auto current_op : current.operators) {
        if (&current_op.get() == &op) {
            break;
        }
        child_pipeline->operators.push_back(current_op);
    }

    return child_pipeline;
}

bool
GPUExecutor::HasResultCollector() {
	return gpu_physical_plan->type == PhysicalOperatorType::RESULT_COLLECTOR;
}

unique_ptr<QueryResult>
GPUExecutor::GetResult() {
	D_ASSERT(HasResultCollector());
	if (!gpu_physical_plan) throw InvalidInputException("gpu_physical_plan is NULL");
	if (gpu_physical_plan.get() == NULL) throw InvalidInputException("gpu_physical_plan is NULL");
	auto &result_collector = gpu_physical_plan.get()->Cast<GPUPhysicalMaterializedCollector>();
	D_ASSERT(result_collector.sink_state);
	result_collector.sink_state = result_collector.GetGlobalSinkState(context);
	unique_ptr<QueryResult> res = result_collector.GetResult(*(result_collector.sink_state));
	return res;
}

}; // namespace duckdb
