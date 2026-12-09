/// @file
/// @brief Implementation of ReadConfig on top of the toml++ library

#include "orchestration/config.h"

#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <string_view>
#include <toml++/toml.hpp>
#include <vector>

namespace signal_processing {

namespace {

// ---- Single values -----------------------------------------------------

// Returns the string stored at key in table.
// value_or returns the empty string if the key is missing or holds another
// type (e.g. input = 3); an empty string is never a valid value either,
// so all cases are rejected.
std::string RequiredString(const toml::table& table, std::string_view key) {
  const std::string value = table[key].value_or(std::string(""));
  if (value.empty()) {
    throw std::invalid_argument("\"" + std::string(key) +
                                "\" is missing or is not a valid string");
  }
  return value;
}

// Converts the text of the "policy" key into the enum value
OutOfRangePolicy ParsePolicy(const std::string& text) {
  if (text == "clamp") {
    return OutOfRangePolicy::kClamp;
  }
  if (text == "rescale") {
    return OutOfRangePolicy::kRescale;
  }
  throw std::invalid_argument(
      "policy must be \"clamp\" or \"rescale\", got \"" + text + "\"");
}

// Converts the text of the "stage" key into the enum value
AnalysisStage ParseStage(const std::string& text) {
  if (text == "input") {
    return AnalysisStage::kInput;
  }
  if (text == "output") {
    return AnalysisStage::kOutput;
  }
  throw std::invalid_argument("stage must be \"input\" or \"output\", got \"" +
                              text + "\"");
}

// ---- One table of an array ---------------------------------------------

// Reads one [[filters]] table: type (string) and cutoff (number)
FilterSpec ParseFilter(const toml::table& table) {
  FilterSpec filter;
  filter.type = RequiredString(table, "type");
  if (!table["cutoff"].is_number()) {
    throw std::invalid_argument(
        "[[filters]]: \"cutoff\" is missing or is not a number");
  }
  filter.cutoff = table["cutoff"].value_or(0.0);
  return filter;
}

// Reads one [[analyses]] table: type is required, then bins for a histogram
// or level for a contour. stage, background, title and plot are optional (if
// missing, the defaults of AnalysisSpec are kept)
AnalysisSpec ParseAnalysis(const toml::table& table) {
  AnalysisSpec analysis;
  analysis.type = RequiredString(table, "type");

  if (analysis.type == "histogram") {
    const auto bins = table["bins"];
    if (!bins.is_integer() || bins.value_or(0) <= 0) {
      throw std::invalid_argument(
          "[[analyses]]: \"bins\" is missing or is not a positive integer");
    }
    // Safe conversion to an unsigned type: the value was checked to be
    // positive
    analysis.bins = static_cast<std::size_t>(bins.value_or(0));
  } else if (analysis.type == "contour") {
    // level is a number or "auto" (chosen from the image with Otsu's method)
    const auto level = table["level"];
    if (level.is_string() && level.value_or(std::string("")) == "auto") {
      analysis.level_auto = true;
    } else if (level.is_number()) {
      analysis.level = level.value_or(0.0);
    } else {
      throw std::invalid_argument(
          "[[analyses]]: \"level\" must be a number or \"auto\"");
    }
  }

  if (table["stage"]) {
    analysis.stage = ParseStage(RequiredString(table, "stage"));
  }
  if (table["background"]) {
    const std::string background = RequiredString(table, "background");
    if (background == "input") {
      analysis.input_background = true;
    } else if (background != "analysed") {
      throw std::invalid_argument(
          "[[analyses]]: \"background\" must be \"input\" or \"analysed\"");
    }
  }
  if (table["title"]) {
    analysis.title = RequiredString(table, "title");
  }
  if (table["plot"]) {
    const std::string plot = RequiredString(table, "plot");
    if (plot == "show") {
      analysis.plot = std::filesystem::path();  // empty path: open a window
    } else {
      analysis.plot = std::filesystem::path(plot);  // path of the PNG file
    }
  }
  return analysis;
}

// ---- Sections of the file ----------------------------------------------

// Reads the optional keys about the output file (policy, max_value);
// if a key is missing, the default of Config is kept
void ReadOutputOptions(const toml::table& root, Config& config) {
  if (root["policy"]) {
    config.policy = ParsePolicy(RequiredString(root, "policy"));
  }

  // max_value is a positive integer or "auto" (same max value as the input)
  const auto max_value = root["max_value"];
  if (max_value) {
    if (max_value.is_string() &&
        max_value.value_or(std::string("")) == "auto") {
      config.max_value_auto = true;
    } else if (max_value.is_integer() && max_value.value_or(0) > 0) {
      config.max_value = max_value.value_or(0);
    } else {
      throw std::invalid_argument(
          "max_value must be a positive integer or \"auto\"");
    }
  }
}

// Reads all the [[filters]] tables, in the order of the file (which is the
// order in which the filters are applied); none if the key is missing
std::vector<FilterSpec> ReadFilters(const toml::table& root) {
  std::vector<FilterSpec> filters_spec;
  const auto filters = root["filters"];
  if (filters) {
    if (!filters.is_array_of_tables()) {
      throw std::invalid_argument("filters must be written as [[filters]]");
    }
    // ref<T>() returns a reference to the node seen as a T, without copying
    // and without checking the type (a wrong T is undefined behavior).
    // Here it is safe: is_array_of_tables() guarantees that filters is an
    // array and that every element is a table.
    for (const toml::node& element : filters.ref<toml::array>()) {
      filters_spec.push_back(ParseFilter(element.ref<toml::table>()));
    }
  }
  return filters_spec;
}

// Reads all the [[analyses]] tables, in the same way as the [[filters]]
std::vector<AnalysisSpec> ReadAnalyses(const toml::table& root) {
  std::vector<AnalysisSpec> analyses_spec;
  const auto analyses = root["analyses"];
  if (analyses) {
    if (!analyses.is_array_of_tables()) {
      throw std::invalid_argument("analyses must be written as [[analyses]]");
    }
    // ref<T>() is safe for the same reason as in ReadFilters
    for (const toml::node& element : analyses.ref<toml::array>()) {
      analyses_spec.push_back(ParseAnalysis(element.ref<toml::table>()));
    }
  }
  return analyses_spec;
}

}  // namespace

Config ReadConfig(const std::filesystem::path& path) {
  if (!std::filesystem::exists(path)) {
    throw std::runtime_error("Configuration file \"" + path.string() +
                             "\" does not exist");
  }
  const toml::table root = toml::parse_file(path.string());

  Config config;
  config.input = RequiredString(root, "input");
  config.output = RequiredString(root, "output");
  ReadOutputOptions(root, config);       // policy, max_value
  config.filters = ReadFilters(root);    // [[filters]]
  config.analyses = ReadAnalyses(root);  // [[analyses]]
  return config;
}

}  // namespace signal_processing
