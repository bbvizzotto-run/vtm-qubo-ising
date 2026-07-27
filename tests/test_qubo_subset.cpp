#include "QuboSubsetSelector.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <vector>
using namespace vtmqubo;

int main()
{
  std::vector<Candidate> c;
  for (std::size_t i=0;i<8;++i)
    c.push_back({i, 10.0 + i, static_cast<uint32_t>(2+i*8), false, false, 0, true});
  c.push_back({8,0.0,1,false,false,0,false}); // mandatory safety candidate

  Config cfg;
  cfg.enabled=true; cfg.targetTotal=4; cfg.maxEligible=8;
  cfg.redundancyWeight=.4; cfg.angularSigma=6; cfg.budgetUs=10000;
  cfg.preserveBestProxy=true;

  for (Solver s: {Solver::TopL,Solver::Greedy,Solver::Exact,Solver::Anneal})
  {
    cfg.solver=s;
    const auto r=selectSubset(c,cfg,{32,32,27});
    assert(r.keepOriginalIndices.size()==4);
    assert(r.changed);
    assert(r.mandatoryCount==1);
    assert(r.eligibleCount==8);
    assert(std::find(r.keepOriginalIndices.begin(),r.keepOriginalIndices.end(),8)!=r.keepOriginalIndices.end());
    assert(std::find(r.keepOriginalIndices.begin(),r.keepOriginalIndices.end(),0)!=r.keepOriginalIndices.end());
  }

  cfg.auditOnly=true;
  const auto audit=selectSubset(c,cfg,{32,32,27});
  assert(!audit.changed);
  assert(audit.keepOriginalIndices.size()==c.size());
  assert(audit.mandatoryCount==1 && audit.eligibleCount==8);
  cfg.auditOnly=false;

  cfg.targetTotal=1; // mandatory set already consumes the declared budget: keep original list.
  const auto safe=selectSubset(c,cfg,{32,32,27});
  assert(!safe.changed);
  assert(safe.fallback);
  assert(safe.keepOriginalIndices.size()==c.size());

  std::cout << "QuboSubsetSelector tests passed\n";
}
