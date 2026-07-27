#!/usr/bin/env python3
from __future__ import annotations
import argparse, json, os, subprocess, time, csv
from pathlib import Path

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('manifest', type=Path)
    ap.add_argument('--vtm-root', type=Path, default=None)
    ap.add_argument('--methods', nargs='+', default=['baseline','topl','greedy','exact','anneal'])
    ap.add_argument('--qps', nargs='+', type=int, default=[22,27,32,37])
    ap.add_argument('--repetitions', type=int, default=3)
    ap.add_argument('--results', type=Path, default=Path('results/ctc'))
    args=ap.parse_args()
    cfg=json.loads(args.manifest.read_text(encoding='utf-8'))
    kit_root=Path(__file__).resolve().parents[1]
    if args.vtm_root is None:
        args.vtm_root = kit_root.parent if (kit_root.parent/'source/Lib/EncoderLib/IntraSearch.cpp').exists() else kit_root/'VTM-24.0-QUBO'
    enc=Path(os.environ.get('VTM_ENCODER', args.vtm_root/'bin/EncoderAppStatic'))
    if not enc.exists(): enc=args.vtm_root/'build/bin/EncoderAppStatic'
    args.results.mkdir(parents=True, exist_ok=True)
    rows=[]
    for seq in cfg['sequences']:
      for method in args.methods:
       for qp in args.qps:
        for rep in range(args.repetitions):
         stem=f"{seq['name']}_{method}_qp{qp}_r{rep+1}"
         env=os.environ.copy()
         env['VTM_QUBO_ENABLE']='0' if method=='baseline' else '1'
         env['VTM_QUBO_AUDIT_ONLY']='0'
         env['VTM_QUBO_SOLVER']='topl' if method=='baseline' else method
         env['VTM_QUBO_K']=str(cfg.get('K',8)); env['VTM_QUBO_L']=str(cfg.get('L',3))
         env['VTM_QUBO_ETA']=str(cfg.get('eta',0.15)); env['VTM_QUBO_SIGMA']=str(cfg.get('sigma',8))
         env['VTM_QUBO_BUDGET_US']=str(cfg.get('budget_us',200)); env['VTM_QUBO_SEED']=str(cfg.get('seed',12345))
         if method == 'baseline': env.pop('VTM_QUBO_LOG', None)
         else: env['VTM_QUBO_LOG']=str((args.results/f'{stem}_cu.csv').resolve())
         cmd=[str(enc),'-c',str(args.vtm_root/'cfg/encoder_intra_vtm.cfg'),'-i',seq['path'],
              '-wdt',str(seq['width']),'-hgt',str(seq['height']),'-fr',str(seq['fps']),
              '-f',str(seq['frames']),'-q',str(qp),'-b',str(args.results/f'{stem}.bin'),'-o','']
         t0=time.perf_counter(); proc=subprocess.run(cmd,env=env,text=True,capture_output=True)
         elapsed=time.perf_counter()-t0
         (args.results/f'{stem}.log').write_text(proc.stdout+'\n'+proc.stderr,encoding='utf-8')
         rows.append({'sequence':seq['name'],'method':method,'qp':qp,'repetition':rep+1,
                      'elapsed_s':elapsed,'returncode':proc.returncode,'bitstream':str(args.results/f'{stem}.bin')})
         with (args.results/'runs.csv').open('w',newline='',encoding='utf-8') as f:
           w=csv.DictWriter(f,fieldnames=rows[0].keys()); w.writeheader(); w.writerows(rows)
         if proc.returncode: raise SystemExit(f'Encoder failed: {stem}; see log')
    print(args.results/'runs.csv')
if __name__=='__main__': main()
