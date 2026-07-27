# VTM-24.0 com seletor QUBO — guia rápido

Este pacote contém a implementação do seletor de subconjuntos, o aplicador de alterações, testes, scripts experimentais e integração contínua. A versão do VTM é fixada em **VTM-24.0**, commit `ca331de230f27e0489df9d2fa6c006e2dcd2ed89`.

## Importante sobre o conteúdo do primeiro ZIP

A árvore original completa do VTM não é duplicada dentro deste primeiro arquivo. Os scripts de bootstrap baixam exatamente a revisão fixada, aplicam o overlay e criam `VTM-24.0-QUBO/`, que passa a conter o código-fonte completo modificado. Isso mantém a proveniência verificável e evita que uma atualização posterior do upstream entre silenciosamente no experimento.

## Windows PowerShell

```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\scripts\bootstrap_vtm24.ps1
.\scripts\build_release.ps1
```

Para gerar um ZIP com a árvore completa já materializada:

```powershell
.\scripts\materialize_and_zip.ps1
```

O arquivo criado será `VTM-24.0-QUBO-full-source.zip`.

## Linux

```bash
chmod +x scripts/*.sh
./scripts/bootstrap_vtm24.sh
./scripts/build_release.sh
```

Para gerar um ZIP com a árvore completa já materializada:

```bash
./scripts/materialize_and_zip.sh
```

## Primeira execução recomendada: auditoria sem poda

Antes de fixar `K_max` e `L`, execute o modo de auditoria. Ele registra a lista real do VTM sem remover candidatos.

```powershell
.\scripts\run_list_audit.ps1 -InputYuv C:\videos\BasketballDrive_1920x1080_50.yuv -Width 1920 -Height 1080 -Fps 50 -Frames 8 -QP 32
```

ou:

```bash
./scripts/run_list_audit.sh /dados/BasketballDrive_1920x1080_50.yuv 1920 1080 50 8 32
```

Depois, resuma os registros:

```bash
python scripts/summarize_cu_latency.py results/audit/*.csv -o results/audit/summary.csv
```

## Publicação no GitHub

Após o bootstrap:

```bash
cd VTM-24.0-QUBO
git init -b main
git add .
git commit -m "Add real-time-oriented QUBO subset selector to VTM-24.0"
git remote add origin URL_DO_REPOSITORIO
git push -u origin main
```

O diretório contém `qubo-repro/` com os scripts e documentos, além de um workflow em `.github/workflows/qubo-build.yml`.

## Estado de validação

O componente C++ foi compilado e testado isoladamente, os scripts Python e shell passaram por validação sintática e o aplicador foi testado contra uma árvore sintética com a estrutura esperada do VTM. A compilação integral do VTM deve ser confirmada localmente ou pelo GitHub Actions, pois o ambiente de geração deste artefato não conseguiu resolver os hosts externos pelo shell.
