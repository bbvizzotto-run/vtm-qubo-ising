#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace vtmqubo
{

enum class Solver
{
  TopL,
  Greedy,
  Exact,
  Anneal
};

struct Candidate
{
  std::size_t originalIndex = 0;
  double      proxyCost = 0.0;
  uint32_t    modeId = 0;
  bool        mipFlag = false;
  bool        mipTransposed = false;
  uint8_t     multiRefIdx = 0;
  bool        proxyAvailable = false;
};

struct Context
{
  int width = 0;
  int height = 0;
  int qp = 0;
};

struct Config
{
  bool        enabled = false;
  bool        auditOnly = false;
  Solver      solver = Solver::Anneal;
  std::size_t targetTotal = 3;
  std::size_t maxEligible = 8;
  double      redundancyWeight = 0.15;
  double      angularSigma = 8.0;
  std::uint64_t budgetUs = 200;
  std::uint64_t seed = 12345;
  bool        preserveBestProxy = true;
  std::string logPath;
};

struct Result
{
  std::vector<std::size_t> keepOriginalIndices;
  double objective = 0.0;
  std::uint64_t elapsedUs = 0;
  std::size_t mandatoryCount = 0;
  std::size_t eligibleCount = 0;
  std::size_t optimizedEligibleCount = 0;
  bool fallback = false;
  bool incomplete = false;
  bool timedOut = false; // measured end-to-end deadline violation
  bool changed = false;
};

const Config& configFromEnvironment();
Result selectSubset(const std::vector<Candidate>& candidates, const Config& cfg, const Context& context = {});
const char* solverName(Solver solver);

} // namespace vtmqubo
