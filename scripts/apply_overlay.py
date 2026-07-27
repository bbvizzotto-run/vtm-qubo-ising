#!/usr/bin/env python3
from __future__ import annotations
import argparse
import shutil
from pathlib import Path

INCLUDE_ANCHOR = '#include "IntraSearch.h"\n'
INCLUDE_LINE = '#include "QuboSubsetSelector.h"\n'
MATH_INCLUDE = '#include <cmath>\n'
INSERT_ANCHOR = '    int numNonISPModes = (int) rdModeList.size();\n'
INSERT_BLOCK = r'''
    // QUBO-guided fixed-budget candidate-subset selection.
    // Unknown proxy-cost entries (e.g., forced MPM/safety candidates) are preserved.
    const auto &quboCfg = vtmqubo::configFromEnvironment();
    if (quboCfg.enabled && !isSecondColorSpace && rdModeList.size() > 1)
    {
      std::vector<vtmqubo::Candidate> quboCandidates;
      quboCandidates.reserve(rdModeList.size());
      for (std::size_t i = 0; i < rdModeList.size(); ++i)
      {
        const bool hasProxy = i < candCostList.size() && std::isfinite(candCostList[i]) && candCostList[i] > 0.0;
        const auto &m = rdModeList[i];
        quboCandidates.push_back({ i, hasProxy ? candCostList[i] : 0.0, m.modeId, m.mipFlg, m.mipTrFlg,
                                   m.mRefId, hasProxy });
      }

      const vtmqubo::Context quboContext{ width, height, cu.qp };
      const auto quboResult = vtmqubo::selectSubset(quboCandidates, quboCfg, quboContext);
      if (quboResult.changed && !quboResult.keepOriginalIndices.empty())
      {
        static_vector<ModeInfo, FAST_UDI_MAX_RDMODE_NUM> filteredModes;
        static_vector<double, FAST_UDI_MAX_RDMODE_NUM> filteredCosts;
        for (const std::size_t idx : quboResult.keepOriginalIndices)
        {
          if (idx >= rdModeList.size()) continue;
          filteredModes.push_back(rdModeList[idx]);
          filteredCosts.push_back(idx < candCostList.size() ? candCostList[idx] : 0.0);
        }
        if (!filteredModes.empty())
        {
          rdModeList = filteredModes;
          candCostList = filteredCosts;
        }
      }
    }

'''

def main() -> None:
    ap = argparse.ArgumentParser(description='Apply the QUBO subset selector overlay to VTM-24.0.')
    ap.add_argument('vtm_root', type=Path)
    ap.add_argument('--overlay', type=Path, default=Path(__file__).resolve().parents[1] / 'overlay')
    args = ap.parse_args()
    root = args.vtm_root.resolve()
    cpp = root / 'source/Lib/EncoderLib/IntraSearch.cpp'
    if not cpp.exists():
        raise SystemExit(f'Not a VTM tree: {cpp} not found')
    text = cpp.read_text(encoding='utf-8')
    if INCLUDE_LINE not in text:
        if INCLUDE_ANCHOR not in text:
            raise SystemExit('IntraSearch include anchor not found; inspect the selected VTM tag.')
        text = text.replace(INCLUDE_ANCHOR, INCLUDE_ANCHOR + INCLUDE_LINE, 1)
    if MATH_INCLUDE not in text:
        text = text.replace(INCLUDE_LINE, INCLUDE_LINE + MATH_INCLUDE, 1)
    if 'QUBO-guided fixed-budget candidate-subset selection.' not in text:
        if INSERT_ANCHOR not in text:
            raise SystemExit('RDO-list insertion anchor not found; inspect IntraSearch.cpp.')
        text = text.replace(INSERT_ANCHOR, INSERT_BLOCK + INSERT_ANCHOR, 1)
    cpp.write_text(text, encoding='utf-8')

    src = args.overlay / 'source/Lib/EncoderLib'
    dst = root / 'source/Lib/EncoderLib'
    for name in ('QuboSubsetSelector.h', 'QuboSubsetSelector.cpp'):
        shutil.copy2(src / name, dst / name)
    print(f'Overlay applied to {root}')

if __name__ == '__main__':
    main()
