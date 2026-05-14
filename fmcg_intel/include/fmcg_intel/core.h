#pragma once

/**
 * @file  core.h
 * @brief Top-level header for the fmcg_core shared library.
 *
 * Aggregates all public headers so consumers can simply:
 *   #include <fmcg_intel/core.h>
 */

#include "config_manager.h"
#include "csv_ingester.h"
#include "review_ingester.h"
#include "data_loader.h"
#include "analytics_engine.h"
#include "model_manager.h"
#include "db_manager.h"
#include "xgboost_wrapper.h"
#include "lstm_forecaster.h"
#include "kmeans_segmenter.h"
