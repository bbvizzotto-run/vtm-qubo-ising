#include "QuboSubsetSelector.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <mutex>
#include <numeric>
#include <random>
#include <sstream>
#include <stdexcept>

namespace vtmqubo
{
namespace
{
using Clock = std::chrono::steady_clock;

bool envBool(const char* name, bool fallback)
{
  const char* v = std::getenv(name);
  if (!v) return fallback;
  const std::string s(v);
  return s == "1" || s == "true" || s == "TRUE" || s == "on" || s == "ON";
}

std::uint64_t envU64(const char* name, std::uint64_t fallback)
{
  const char* v = std::getenv(name);
  if (!v || !*v) return fallback;
  try { return static_cast<std::uint64_t>(std::stoull(v)); }
  catch (...) { return fallback; }
}

double envDouble(const char* name, double fallback)
{
  const char* v = std::getenv(name);
  if (!v || !*v) return fallback;
  try { return std::stod(v); }
  catch (...) { return fallback; }
}

Solver envSolver(const char* name, Solver fallback)
{
  const char* v = std::getenv(name);
  if (!v) return fallback;
  const std::string s(v);
  if (s == "topl") return Solver::TopL;
  if (s == "greedy") return Solver::Greedy;
  if (s == "exact") return Solver::Exact;
  if (s == "anneal" || s == "sa") return Solver::Anneal;
  return fallback;
}

struct WorkCandidate
{
  Candidate c;
  double normalizedCost = 0.0;
};

double similarity(const Candidate& a, const Candidate& b, double sigma)
{
  if (a.mipFlag != b.mipFlag) return 0.03;

  const double safeSigma = std::max(0.5, sigma);
  if (a.mipFlag)
  {
    const double d = std::abs(static_cast<double>(a.modeId) - static_cast<double>(b.modeId));
    double sim = std::exp(-(d * d) / (2.0 * safeSigma * safeSigma));
    if (a.mipTransposed != b.mipTransposed) sim *= 0.65;
    return std::clamp(sim, 0.0, 1.0);
  }

  if (a.modeId == b.modeId)
  {
    return a.multiRefIdx == b.multiRefIdx ? 1.0 : 0.90;
  }

  // Planar and DC are treated as distinct non-angular families.
  if (a.modeId <= 1 || b.modeId <= 1) return 0.08;

  const double d = std::abs(static_cast<double>(a.modeId) - static_cast<double>(b.modeId));
  return std::clamp(std::exp(-(d * d) / (2.0 * safeSigma * safeSigma)), 0.0, 1.0);
}

double objective(const std::vector<WorkCandidate>& pool, const std::vector<std::size_t>& selected,
                 double eta, double sigma)
{
  double value = 0.0;
  for (std::size_t i : selected) value += pool[i].normalizedCost;
  for (std::size_t a = 0; a < selected.size(); ++a)
  {
    for (std::size_t b = a + 1; b < selected.size(); ++b)
    {
      value += eta * similarity(pool[selected[a]].c, pool[selected[b]].c, sigma);
    }
  }
  return value;
}

std::vector<std::size_t> topL(const std::vector<WorkCandidate>& pool, std::size_t count, bool preserveAnchor)
{
  std::vector<std::size_t> order(pool.size());
  std::iota(order.begin(), order.end(), 0);
  std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return pool[a].normalizedCost < pool[b].normalizedCost;
  });
  order.resize(std::min(count, order.size()));
  if (preserveAnchor && !order.empty())
  {
    const auto anchor = std::min_element(pool.begin(), pool.end(), [](const WorkCandidate& a, const WorkCandidate& b) {
      return a.normalizedCost < b.normalizedCost;
    }) - pool.begin();
    if (std::find(order.begin(), order.end(), static_cast<std::size_t>(anchor)) == order.end())
      order.back() = static_cast<std::size_t>(anchor);
  }
  std::sort(order.begin(), order.end());
  order.erase(std::unique(order.begin(), order.end()), order.end());
  return order;
}

std::vector<std::size_t> greedy(const std::vector<WorkCandidate>& pool, std::size_t count,
                                bool preserveAnchor, double eta, double sigma)
{
  if (count == 0 || pool.empty()) return {};
  std::vector<std::size_t> selected;
  if (preserveAnchor)
  {
    auto it = std::min_element(pool.begin(), pool.end(), [](const WorkCandidate& a, const WorkCandidate& b) {
      return a.normalizedCost < b.normalizedCost;
    });
    selected.push_back(static_cast<std::size_t>(std::distance(pool.begin(), it)));
  }
  while (selected.size() < count)
  {
    double best = std::numeric_limits<double>::infinity();
    std::size_t bestIdx = pool.size();
    for (std::size_t i = 0; i < pool.size(); ++i)
    {
      if (std::find(selected.begin(), selected.end(), i) != selected.end()) continue;
      auto trial = selected;
      trial.push_back(i);
      const double e = objective(pool, trial, eta, sigma);
      if (e < best) { best = e; bestIdx = i; }
    }
    if (bestIdx == pool.size()) break;
    selected.push_back(bestIdx);
  }
  std::sort(selected.begin(), selected.end());
  return selected;
}

void enumerateCombinations(const std::vector<WorkCandidate>& pool, std::size_t start, std::size_t need,
                           std::vector<std::size_t>& current, std::vector<std::size_t>& best,
                           double& bestValue, bool preserveAnchor, std::size_t anchor,
                           double eta, double sigma, const Clock::time_point& deadline, bool& timedOut)
{
  if (Clock::now() >= deadline) { timedOut = true; return; }
  if (need == 0)
  {
    if (preserveAnchor && std::find(current.begin(), current.end(), anchor) == current.end()) return;
    const double e = objective(pool, current, eta, sigma);
    if (e < bestValue) { bestValue = e; best = current; }
    return;
  }
  if (pool.size() - start < need) return;
  for (std::size_t i = start; i + need <= pool.size(); ++i)
  {
    current.push_back(i);
    enumerateCombinations(pool, i + 1, need - 1, current, best, bestValue,
                          preserveAnchor, anchor, eta, sigma, deadline, timedOut);
    current.pop_back();
    if (timedOut) return;
  }
}

std::vector<std::size_t> exact(const std::vector<WorkCandidate>& pool, std::size_t count,
                               bool preserveAnchor, double eta, double sigma,
                               const Clock::time_point& deadline, bool& timedOut)
{
  const auto anchor = static_cast<std::size_t>(std::distance(pool.begin(),
    std::min_element(pool.begin(), pool.end(), [](const WorkCandidate& a, const WorkCandidate& b) {
      return a.normalizedCost < b.normalizedCost;
    })));
  std::vector<std::size_t> current, best;
  double bestValue = std::numeric_limits<double>::infinity();
  enumerateCombinations(pool, 0, count, current, best, bestValue, preserveAnchor, anchor,
                        eta, sigma, deadline, timedOut);
  return best;
}

std::vector<std::size_t> anneal(const std::vector<WorkCandidate>& pool, std::size_t count,
                                bool preserveAnchor, double eta, double sigma,
                                std::uint64_t seed, const Clock::time_point& deadline, bool& timedOut)
{
  auto current = greedy(pool, count, preserveAnchor, eta, sigma);
  if (current.size() != count) return current;
  auto best = current;
  double currentE = objective(pool, current, eta, sigma);
  double bestE = currentE;

  const auto anchor = static_cast<std::size_t>(std::distance(pool.begin(),
    std::min_element(pool.begin(), pool.end(), [](const WorkCandidate& a, const WorkCandidate& b) {
      return a.normalizedCost < b.normalizedCost;
    })));
  std::mt19937_64 rng(seed);
  std::uniform_real_distribution<double> uniform(0.0, 1.0);
  std::uint64_t iter = 0;

  while (Clock::now() < deadline)
  {
    ++iter;
    std::vector<std::size_t> removable;
    for (std::size_t p = 0; p < current.size(); ++p)
      if (!preserveAnchor || current[p] != anchor) removable.push_back(p);
    if (removable.empty()) break;

    std::vector<std::size_t> outside;
    for (std::size_t i = 0; i < pool.size(); ++i)
      if (std::find(current.begin(), current.end(), i) == current.end()) outside.push_back(i);
    if (outside.empty()) break;

    const std::size_t pos = removable[static_cast<std::size_t>(rng() % removable.size())];
    const std::size_t incoming = outside[static_cast<std::size_t>(rng() % outside.size())];
    auto trial = current;
    trial[pos] = incoming;
    std::sort(trial.begin(), trial.end());
    const double trialE = objective(pool, trial, eta, sigma);

    const double progress = std::min(1.0, static_cast<double>(iter) / 5000.0);
    const double temperature = 0.25 * std::pow(0.002 / 0.25, progress);
    const double delta = trialE - currentE;
    if (delta <= 0.0 || uniform(rng) < std::exp(-delta / std::max(temperature, 1e-9)))
    {
      current = std::move(trial);
      currentE = trialE;
      if (currentE < bestE) { best = current; bestE = currentE; }
    }
  }
  timedOut = false; // Reaching the assigned annealing budget is normal operation.
  return best;
}

void appendLog(const Config& cfg, const Context& ctx, const Result& result)
{
  if (cfg.logPath.empty()) return;
  static std::mutex m;
  static std::atomic<std::uint64_t> callId{0};
  std::lock_guard<std::mutex> lock(m);
  std::ifstream probe(cfg.logPath);
  const bool exists = probe.good();
  probe.close();
  std::ofstream out(cfg.logPath, std::ios::app);
  if (!out) return;
  if (!exists)
  {
    out << "call_id,width,height,qp,solver,audit_only,target_total,max_eligible,mandatory,eligible_total,eligible_optimized,kept,elapsed_us,objective,incomplete,deadline_violation,fallback,changed\n";
  }
  out << callId.fetch_add(1) << ',' << ctx.width << ',' << ctx.height << ',' << ctx.qp << ','
      << solverName(cfg.solver) << ',' << (cfg.auditOnly ? 1 : 0) << ',' << cfg.targetTotal << ',' << cfg.maxEligible << ','
      << result.mandatoryCount << ',' << result.eligibleCount << ',' << result.optimizedEligibleCount << ','
      << result.keepOriginalIndices.size() << ',' << result.elapsedUs << ',' << result.objective << ','
      << (result.incomplete ? 1 : 0) << ',' << (result.timedOut ? 1 : 0) << ','
      << (result.fallback ? 1 : 0) << ',' << (result.changed ? 1 : 0) << '\n';
}

} // namespace

const char* solverName(Solver solver)
{
  switch (solver)
  {
    case Solver::TopL: return "topl";
    case Solver::Greedy: return "greedy";
    case Solver::Exact: return "exact";
    case Solver::Anneal: return "anneal";
  }
  return "unknown";
}

const Config& configFromEnvironment()
{
  static const Config cfg = [] {
    Config c;
    c.enabled = envBool("VTM_QUBO_ENABLE", false);
    c.auditOnly = envBool("VTM_QUBO_AUDIT_ONLY", false);
    c.solver = envSolver("VTM_QUBO_SOLVER", Solver::Anneal);
    c.targetTotal = static_cast<std::size_t>(envU64("VTM_QUBO_L", 3));
    c.maxEligible = static_cast<std::size_t>(envU64("VTM_QUBO_K", 8));
    c.redundancyWeight = envDouble("VTM_QUBO_ETA", 0.15);
    c.angularSigma = envDouble("VTM_QUBO_SIGMA", 8.0);
    c.budgetUs = envU64("VTM_QUBO_BUDGET_US", 200);
    c.seed = envU64("VTM_QUBO_SEED", 12345);
    c.preserveBestProxy = envBool("VTM_QUBO_ANCHOR", true);
    if (const char* path = std::getenv("VTM_QUBO_LOG")) c.logPath = path;
    return c;
  }();
  return cfg;
}

Result selectSubset(const std::vector<Candidate>& candidates, const Config& cfg, const Context& context)
{
  const auto start = Clock::now();
  const auto declaredDeadline = start + std::chrono::microseconds(std::max<std::uint64_t>(1, cfg.budgetUs));
  Result result;

  auto keepAll = [&]() {
    result.keepOriginalIndices.clear();
    for (const auto& c : candidates) result.keepOriginalIndices.push_back(c.originalIndex);
    result.changed = false;
  };
  auto finish = [&]() -> Result {
    result.elapsedUs = static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - start).count());
    result.timedOut = result.elapsedUs > cfg.budgetUs;
    appendLog(cfg, context, result);
    return result;
  };

  if (!cfg.enabled || candidates.size() <= 1 || cfg.targetTotal == 0)
  {
    keepAll();
    result.fallback = true;
    return finish();
  }

  std::vector<std::size_t> mandatory;
  std::vector<WorkCandidate> fullPool;
  for (const auto& c : candidates)
  {
    if (!c.proxyAvailable || !std::isfinite(c.proxyCost) || c.proxyCost <= 0.0)
      mandatory.push_back(c.originalIndex);
    else
      fullPool.push_back({c, 0.0});
  }
  result.mandatoryCount = mandatory.size();
  result.eligibleCount = fullPool.size();

  if (cfg.auditOnly)
  {
    keepAll();
    result.optimizedEligibleCount = std::min(fullPool.size(), cfg.maxEligible);
    return finish();
  }

  std::stable_sort(fullPool.begin(), fullPool.end(), [](const WorkCandidate& a, const WorkCandidate& b) {
    return a.c.proxyCost < b.c.proxyCost;
  });
  std::vector<WorkCandidate> pool = fullPool;
  if (pool.size() > cfg.maxEligible) pool.resize(cfg.maxEligible);
  result.optimizedEligibleCount = pool.size();

  const std::size_t desiredEligible = cfg.targetTotal > mandatory.size() ? cfg.targetTotal - mandatory.size() : 0;
  if (pool.empty() || desiredEligible == 0 || desiredEligible >= pool.size())
  {
    keepAll();
    result.fallback = true;
    return finish();
  }

  const double minCost = pool.front().c.proxyCost;
  const double maxCost = std::max_element(pool.begin(), pool.end(), [](const WorkCandidate& a, const WorkCandidate& b) {
    return a.c.proxyCost < b.c.proxyCost;
  })->c.proxyCost;
  const double span = std::max(maxCost - minCost, 1e-12);
  for (auto& w : pool) w.normalizedCost = (w.c.proxyCost - minCost) / span;

  if (Clock::now() >= declaredDeadline)
  {
    keepAll();
    result.fallback = true;
    result.incomplete = true;
    return finish();
  }

  std::vector<std::size_t> selected;
  bool solverIncomplete = false;
  switch (cfg.solver)
  {
    case Solver::TopL:
      selected = topL(pool, desiredEligible, cfg.preserveBestProxy);
      break;
    case Solver::Greedy:
      selected = greedy(pool, desiredEligible, cfg.preserveBestProxy, cfg.redundancyWeight, cfg.angularSigma);
      break;
    case Solver::Exact:
      selected = exact(pool, desiredEligible, cfg.preserveBestProxy, cfg.redundancyWeight, cfg.angularSigma,
                       declaredDeadline, solverIncomplete);
      break;
    case Solver::Anneal:
      selected = anneal(pool, desiredEligible, cfg.preserveBestProxy, cfg.redundancyWeight, cfg.angularSigma,
                        cfg.seed, declaredDeadline, solverIncomplete);
      break;
  }

  result.incomplete = solverIncomplete;
  if (solverIncomplete || selected.size() != desiredEligible)
  {
    selected = topL(pool, desiredEligible, cfg.preserveBestProxy);
    result.fallback = true;
  }
  result.objective = objective(pool, selected, cfg.redundancyWeight, cfg.angularSigma);
  result.keepOriginalIndices = mandatory;
  for (std::size_t i : selected) result.keepOriginalIndices.push_back(pool[i].c.originalIndex);
  std::sort(result.keepOriginalIndices.begin(), result.keepOriginalIndices.end());
  result.keepOriginalIndices.erase(std::unique(result.keepOriginalIndices.begin(), result.keepOriginalIndices.end()),
                                   result.keepOriginalIndices.end());

  if (result.keepOriginalIndices.empty())
  {
    keepAll();
    result.fallback = true;
  }
  else
  {
    result.changed = result.keepOriginalIndices.size() < candidates.size();
  }
  return finish();
}

} // namespace vtmqubo
