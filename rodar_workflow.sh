#!/usr/bin/env bash
set -u

PASTA_IMAGENS="imagens_pgm"
SAIDA_DIR="saida"
BPPS=("$@")
if [ ${#BPPS[@]} -eq 0 ]; then
    BPPS=("1.0")
fi

if [ ! -d "$PASTA_IMAGENS" ]; then
    echo "Erro: pasta '$PASTA_IMAGENS' nao encontrada." >&2
    exit 1
fi

make || exit 1

rm -rf "$SAIDA_DIR"
mkdir -p "$SAIDA_DIR/bin" "$SAIDA_DIR/reconstruidas"

rm -f resultados.csv

shopt -s nullglob
IMAGENS=("$PASTA_IMAGENS"/*.pgm)
if [ ${#IMAGENS[@]} -eq 0 ]; then
    echo "Nenhuma imagem .pgm encontrada em '$PASTA_IMAGENS'." >&2
    exit 1
fi

TOTAL=0
FALHAS=0

for bpp in "${BPPS[@]}"; do
    for img in "${IMAGENS[@]}"; do
        nome=$(basename "$img" .pgm)
        bin="$SAIDA_DIR/bin/${nome}_bpp${bpp}.bin"
        rec="$SAIDA_DIR/reconstruidas/${nome}_bpp${bpp}.pgm"
        TOTAL=$((TOTAL + 1))

        echo "=== [$TOTAL] $nome (bpp=$bpp) ==="
        if ! ./encoder "$img" "$bin" --bpp "$bpp"; then
            echo "Falha no encoder: $img" >&2
            FALHAS=$((FALHAS + 1))
            continue
        fi
        if ! ./decoder "$bin" "$rec"; then
            echo "Falha no decoder: $img" >&2
            FALHAS=$((FALHAS + 1))
            continue
        fi
        if ! ./avaliador "$img" "$rec" "$bin" "bpp=$bpp"; then
            echo "Falha no avaliador: $img" >&2
            FALHAS=$((FALHAS + 1))
            continue
        fi
    done
done

echo ""
echo "Concluido: $((TOTAL - FALHAS))/$TOTAL processadas com sucesso."
echo "Planilha gerada: resultados.csv"
echo "Reconstruidas: $SAIDA_DIR/reconstruidas/"
echo "Bitstreams: $SAIDA_DIR/bin/"
exit $((FALHAS > 0 ? 1 : 0))