# VTM-QUBO-Ising: Seleção de Subconjuntos de Candidatos para VTM-24.0

Este repositório fornece uma infraestrutura para integrar e avaliar um **seletor de subconjuntos de candidatos baseado em QUBO** dentro do software de referência **Versatile Video Coding (VVC)** (**VTM-24.0**). O seletor otimiza o processo de decisão de modo intra ao reduzir o número de candidatos avaliados no laço final de otimização rate-distortion (RDO).

## Visão Geral

A implementação em C++ intercepta a lista regular de candidatos do VTM após a decisão de modo aproximada (RMD), mas antes da etapa final de RDO. Suporta várias estratégias de seleção:
- **Top-L**: Seleção determinística dos melhores candidatos por custo proxy.
- **Greedy**: Heurística rápida para relevância e diversidade.
- **Exact Enumeration**: Busca exaustiva do subconjunto ideal para instâncias pequenas.
- **Simulated Annealing**: Solver Ising orientado a tempo real para otimização de cardinalidade fixa.

## Estrutura do Repositório

- `overlay/`: Código-fonte C++ do `QuboSubsetSelector` e ganchos de integração.
- `scripts/`: Ferramentas para bootstrap do VTM, compilação e execução de experimentos.
- `docs/`: Notas técnicas sobre implementação, estágios de experimento e validação.
- `tests/`: Testes unitários isolados para o componente seletor.
- `experiments/`: Modelos de configuração para varreduras do encoder.

## Como Começar

### 1. Materializar a Árvore de Código do VTM Modificada

Este repositório contém a camada de modificação. Para criar uma árvore completa do VTM-24.0 com o seletor integrado, execute o script de bootstrap:

#### Linux
```bash
chmod +x scripts/*.sh
./scripts/bootstrap_vtm24.sh
```

#### Windows (PowerShell)
```powershell
Set-ExecutionPolicy -Scope Process Bypass
.\scripts\bootstrap_vtm24.ps1
```

O script baixará a tag oficial do VTM-24.0 (`ca331de2`) e aplicará os patches de `overlay`. A árvore resultante estará em `VTM-24.0-QUBO/`.

### 2. Compilar o Encoder

Você pode compilar o VTM modificado usando os scripts fornecidos:

```bash
./scripts/build_release.sh
```

### 3. Uso e Validação

#### Estágio 0: Auditoria da Lista de Candidatos
Antes de habilitar a poda, execute uma auditoria para caracterizar o comportamento do encoder:

```bash
./scripts/run_list_audit.sh INPUT.yuv LARGURA ALTURA FPS QUADROS QP
python3 scripts/summarize_cu_latency.py results/audit/*.csv -o results/audit/summary.csv
```

#### Executando Experimentos
Habilite o seletor via variáveis de ambiente:

```bash
export VTM_QUBO_ENABLE=1
export VTM_QUBO_SOLVER=anneal
export VTM_QUBO_L=3
export VTM_QUBO_K=8
./scripts/run_ai_example.sh INPUT.yuv LARGURA ALTURA FPS QUADROS QP
```

## Configuração em Tempo de Execução

O comportamento do seletor é controlado por variáveis de ambiente:
- `VTM_QUBO_ENABLE`: Habilita/desabilita o seletor (`0` ou `1`).
- `VTM_QUBO_AUDIT_ONLY`: Registra estatísticas sem modificar a lista (`0` or `1`).
- `VTM_QUBO_SOLVER`: Estratégia de seleção (`topl`, `greedy`, `exact`, `anneal`).
- `VTM_QUBO_K`: Tamanho máximo do conjunto de candidatos elegíveis.
- `VTM_QUBO_L`: Tamanho alvo da lista final para o RDO.
- `VTM_QUBO_ETA`: Peso para a penalidade de redundância no objetivo QUBO.
- `VTM_QUBO_SIGMA`: Fator de escala para similaridade angular.
- `VTM_QUBO_BUDGET_US`: Orçamento de tempo em microssegundos para o solver.

## Validação Externa

Para verificar a integração de forma independente:
1. Execute `tests/build/test_qubo_subset` para validar a lógica do seletor C++.
2. Compare o bitstream de `VTM_QUBO_ENABLE=0` com o baseline do VTM-24.0 para garantir que não haja regressão.
3. Use o modo de auditoria para verificar se a instrumentação não afeta os resultados da codificação.

## Licença

Este projeto é destinado a pesquisa e avaliação. Consulte `LICENSE_NOTICE.md` e a licença original do VTM para os termos de uso.
