<!--
/*********************************************************/
/* Aluno: Pedro Henrique Lopes Sá de Farias              */
/* Matricula: 20261045050299                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao MinGW-W64 x86_64-ucrt-posix-seh*/
/*********************************************************/
-->

<!--
/*********************************************************/
/* Aluno: Pedro Gilson Lima Brilhante                    */
/* Matricula: 20261045050280                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc (GCC) 16.2.1 20261029 (Red Hat 16.2.1-3) */
/*********************************************************/
-->

<div align="center">
  <h1>Projeto Final — Laboratório de Programação (BTC)</h1>
  <p>
    Compressão de imagens PGM em tons de cinza com perdas via <strong>Block Truncation Coding (BTC)</strong><br>
    IFCE Campus Maracanaú · <code>04.505.23</code> · 2026.2 · Prof. Daniel Ferreira
  </p>
  <p>
    <a href="https://github.com/PedrooH0">Pedro Henrique</a> •
    <a href="https://github.com/pedroglb-dev">Pedro Gilson</a> •
    <a href="https://github.com/GustavoM137">Gustavo Menezes</a> •
    <a href="https://github.com/Gabriel-fsv">Francisco Gabriel</a>
  </p>
</div>

---

## 1. Visão geral

Implementação em **Linguagem C** (exclusivamente biblioteca padrão) para compressão, reconstrução e avaliação de imagens **PGM** (`P2` e `P5`) quadradas (`128×128` a `1024×1024`) baseadas em **BTC / AMBTC**, com particionamento adaptativo em árvore quaternária, controle de taxa-distorção (`--bpp`) e codificação entrópica.

```text
entrada.pgm ──► encoder ──► saida.bin ──► decoder ──► reconstruida.pgm
     │                         │                           │
     └─────────────────────────┴──────► avaliador ◄────────┘
                                            │
                                            ▼
                                      resultados.csv
```

- **`encoder`**: valida a imagem PGM de entrada, aplica compressão e grava o bitstream binário com cabeçalho próprio.
- **`decoder`**: lê **apenas** o arquivo de bitstream (todos os parâmetros vêm no cabeçalho) e reconstrói a imagem PGM.
- **`avaliador`**: calcula `MSE`, `PSNR` (dB) e `bpp` (considerando o tamanho total do bitstream, incluindo cabeçalho) e anexa a linha correspondente em `resultados.csv`.

---

## 2. Organização do repositório

| Caminho | Função |
| :--- | :--- |
| `encoder.c`, `decoder.c`, `avaliador.c` | Pontos de entrada dos três executáveis exigidos pelo roteiro |
| `pgm.c`, `lib/pgm.h` | Leitura, validação e escrita de imagens PGM (`P2` e `P5`) |
| `bitstream.c`, `lib/bitstream.h` | Manipulação de bits e leitura/escrita de cabeçalho binário |
| `btc.c`, `btcdec.c`, `lib/btc.h` | Codificação e decodificação BTC/AMBTC |
| `arvore.c`, `codec.c`, `lib/codec.h` | Árvore quaternária adaptativa, controle `--bpp` e codificação entrópica |
| `imagens_pgm/` | Conjunto de 37 imagens oficiais da competição |
| `resultados.csv` | Métricas individuais consolidadas geradas pelo `avaliador` |
| `Makefile` | Compilação separada e linkedição |
| `rodar_workflow.sh` | Script auxiliar para execução em lote sobre `imagens_pgm/` |
| `ler.c`, `ttime.c` | Utilitários auxiliares de desenvolvimento/inspeção (fora do contrato do `decoder`) |

---

## 3. Como compilar e rodar

Para compilar de forma limpa usando o `Makefile`:

```sh
make clean
make
```

Execução manual dos três programas independentes:

```sh
./encoder <entrada.pgm> <saida.bin> [parametros]
./decoder <saida.bin> <reconstruida.pgm>
./avaliador <entrada.pgm> <reconstruida.pgm> <saida.bin>
```

Execução automatizada em lote (benchmark das imagens oficiais):

```sh
bash rodar_workflow.sh
```

> **Reprodutibilidade:** o `decoder` não recebe nenhum parâmetro além de `<saida.bin>` e `<reconstruida.pgm>`.

---

## 4. Evolução dos resultados

Valores consolidados a partir de `resultados.csv` nas versões submetidas ao longo da competição:

| Versão / Commit | Descrição da melhoria | bpp máximo | PSNR médio (dB) | Fonte |
| :--- | :--- | :---: | :---: | :--- |
| `<commit-base>` | AMBTC básico (referência) | `<bpp>` | `<psnr>` | `<tag/branch>` |
| `<commit-intermediario>` | `<descrever melhoria>` | `<bpp>` | `<psnr>` | `<tag/branch>` |
| `<commit-final>` | Árvore quaternária + `--bpp` + codificação entrópica | `<bpp>` | `<psnr>` | `resultados.csv` |

---

## 5. Ferramentas utilizadas

- Visual Studio Code
- GCC / MinGW-W64 e GNU Make
- Git e GitHub
- Claude (IA generativa)

---

## 6. Divisão de responsabilidades da equipe

- **Pedro Henrique Lopes Sá de Farias:** `<módulos/funções>`
- **Pedro Gilson Lima Brilhante:** `<módulos/funções>`
- **Gustavo Menezes:** `<módulos/funções>`
- **Francisco Gabriel:** `<módulos/funções>`

---

## 7. Declaração de uso de IA

- **Ferramenta utilizada:** Claude (`<modelo/versão>`).
- **Finalidades:**
  - Leitura e roteirização do PDF do trabalho final para divisão de papéis entre os integrantes.
  - Esclarecimento de dúvidas conceituais sobre BTC/AMBTC, bitstream, árvore quaternária e codificação entrópica.
  - Apoio na geração e revisão de trechos de código, melhorias de organização e redação deste `README.md`.
- **Arquivos/funções com contribuição de IA e verificação pela equipe:**
  - `<listar exatamente os arquivos/funções que tiveram apoio de IA>`.
  - Todo código sugerido foi lido, compilado com `make`, validado nas imagens oficiais e adaptado pela equipe para garantir conformidade com a biblioteca padrão de C e domínio completo na apresentação.
- **Exemplos dos principais prompts utilizados:**
  - `"<inserir prompt real 1 usado pela equipe>"`
  - `"<inserir prompt real 2 usado pela equipe>"`

---

## 8. Limitações e pendências conhecidas

- `<registrar limitações reais verificadas no código/CSV, ex.: comportamento com maxval < 255, tempo de execução no laboratório, etc.>`