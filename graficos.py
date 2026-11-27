#!/usr/bin/env python3
"""graficos.py — gera os gráficos do Trabalho 2 a partir do CSV do benchmark.

Uso:
    python3 graficos.py resultados.csv
    python3 graficos.py resultados.csv resultados_variacao.csv

Com um arquivo, gera os gráficos das três estruturas.
Com dois arquivos, gera também a comparação da HASH entre a configuração
padrão (1º arquivo) e a variação do seu grupo (2º arquivo).

As figuras vão para a pasta graficos/ (PNG, prontas para colar no Word).
Também é gerado graficos/tabela_resumo.txt com os números do maior N.

Requer apenas matplotlib:   pip install matplotlib

Estruturas de Dados II (CMP2109) — PUC Goiás — Trabalho 2
"""
import csv
import math
import os
import sys

import matplotlib
matplotlib.use("Agg")                      # gera arquivos sem abrir janela
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter

PASTA = "graficos"

# Cor, marcador e estilo de linha por estrutura. Marcador e linha diferentes
# garantem que o gráfico continua legível impresso em preto e branco.
ESTILO = {
    "hash":        dict(color="#257de0", marker="o", linestyle="-",  label="Hash"),
    "avl":         dict(color="#f47230", marker="s", linestyle="--", label="AVL"),
    "rubro_negra": dict(color="#00a888", marker="^", linestyle="-.", label="Rubro-Negra"),
}
REFERENCIA = dict(color="#8a8a8a", linewidth=1.2, linestyle=":")
CENARIOS = [("aleatorio", "Inserção em ordem aleatória"),
            ("ordenado", "Inserção em ordem crescente")]
OPERACOES = {
    "insercao": "Inserção de N chaves",
    "busca_sucesso": "Busca com sucesso (N buscas)",
    "busca_falha": "Busca sem sucesso (N buscas)",
    "percurso_ordenado": "Listar as N chaves em ordem",
    "remocao": "Remoção de N/2 chaves",
}

plt.rcParams.update({
    "figure.dpi": 110, "savefig.dpi": 150, "font.size": 10,
    "axes.spines.top": False, "axes.spines.right": False,
    "axes.grid": True, "grid.color": "#e3e3e3", "grid.linewidth": 0.8,
    "axes.edgecolor": "#9a9a9a", "axes.titlesize": 11,
    "lines.linewidth": 2, "lines.markersize": 6, "legend.frameon": False,
})


# ---------------------------------------------------------------- leitura
def ler_csv(caminho):
    """Devolve (parametros, linhas). A 1ª linha '# ...' traz os parâmetros."""
    with open(caminho, encoding="utf-8") as f:
        texto = f.read().splitlines()
    parametros = ""
    dados = []
    for linha in texto:
        if linha.startswith("#"):
            parametros = linha.lstrip("# ").strip()
        elif linha.strip():
            dados.append(linha)
    linhas = []
    for r in csv.DictReader(dados):
        r["n"] = int(r["n"])
        r["tempo_ms"] = float(r["tempo_ms"])
        r["comparacoes"] = int(r["comparacoes"])
        r["rotacoes"] = int(r["rotacoes"])
        for campo in ("altura", "maior_lista", "rehashes", "colisoes", "movidas"):
            r[campo] = int(r[campo]) if r[campo] != "" else None
        r["fator_carga"] = float(r["fator_carga"]) if r["fator_carga"] != "" else None
        linhas.append(r)
    return parametros, linhas


def serie(linhas, estrutura, cenario, operacao, campo):
    """Lista ordenada de (N, valor) para um recorte do CSV."""
    pts = [(r["n"], r[campo]) for r in linhas
           if r["estrutura"] == estrutura and r["cenario"] == cenario
           and r["operacao"] == operacao and r[campo] is not None]
    return sorted(pts)


def formatar_n(x, _pos=None):
    if x >= 1e6:
        return f"{x/1e6:g}M"
    if x >= 1e3:
        return f"{x/1e3:g}k"
    return f"{x:g}"


def eixo_n(ax):
    """Eixo x em escala logarítmica: N = 1k, 2k, 5k... ficam igualmente
    espaçados por década, como devem (e não como rótulos de categoria)."""
    ax.set_xscale("log")
    ax.xaxis.set_major_formatter(FuncFormatter(formatar_n))
    ax.xaxis.set_minor_formatter(FuncFormatter(lambda x, p: ""))
    ax.set_xlabel("N (número de chaves, escala log)")


def plotar(ax, pts, est, **extra):
    if not pts:
        return
    xs, ys = zip(*pts)
    estilo = dict(ESTILO[est])
    estilo.update(extra)
    ax.plot(xs, ys, **estilo)


def salvar(fig, nome):
    os.makedirs(PASTA, exist_ok=True)
    caminho = os.path.join(PASTA, nome)
    fig.savefig(caminho, bbox_inches="tight", facecolor="white")
    plt.close(fig)
    print("  gerado:", caminho)


def rodape(fig, parametros):
    if parametros:
        fig.text(0.01, -0.05, "Parâmetros: " + parametros, fontsize=7.5,
                 color="#666666", ha="left", va="top")


# ---------------------------------------------------------------- figuras
def fig_tempo(linhas, parametros, operacao, numero):
    """Tempo (mediana) x N, um painel por cenário. Escala log-log: uma
    reta de inclinação 1 indica crescimento proporcional a N."""
    fig, eixos = plt.subplots(1, 2, figsize=(10, 3.8), sharey=True)
    for ax, (cen, titulo) in zip(eixos, CENARIOS):
        for est in ESTILO:
            plotar(ax, serie(linhas, est, cen, operacao, "tempo_ms"), est)
        eixo_n(ax)
        ax.set_yscale("log")
        ax.set_title(titulo)
    eixos[0].set_ylabel("Tempo total (ms, escala log)")
    eixos[0].legend(loc="upper left")
    fig.suptitle(f"Tempo — {OPERACOES[operacao]}", fontweight="bold", y=1.02)
    rodape(fig, parametros)
    salvar(fig, f"{numero:02d}_tempo_{operacao}.png")


def fig_comparacoes(linhas, parametros, numero):
    """Comparações POR OPERAÇÃO x N. Com x em escala log, uma função
    c·log2(N) vira RETA e O(1) vira linha horizontal: é aqui que se 'vê'
    a complexidade nos dados."""
    ops = [("busca_sucesso", "Busca com sucesso"), ("insercao", "Inserção")]
    fig, eixos = plt.subplots(2, 2, figsize=(10, 7), sharex=True)
    for i, (op, nome_op) in enumerate(ops):
        for j, (cen, titulo) in enumerate(CENARIOS):
            ax = eixos[i][j]
            ns = []
            for est in ESTILO:
                pts = [(n, c / n) for n, c in serie(linhas, est, cen, op, "comparacoes")]
                plotar(ax, pts, est)
                ns += [n for n, _ in pts]
            if ns:
                xs = sorted(set(ns))
                ax.plot(xs, [math.log2(n) for n in xs], label="log₂ N (referência)",
                        **REFERENCIA)
            ax.set_title(f"{nome_op} — {titulo.lower()}")
            ax.set_ylim(bottom=0)
            if i == 1:
                eixo_n(ax)
            if j == 0:
                ax.set_ylabel("Comparações por operação")
    eixos[0][0].legend(loc="upper left")
    fig.suptitle("Comparações por operação (contagem exata, sem ruído de tempo)",
                 fontweight="bold", y=1.0)
    fig.tight_layout()
    rodape(fig, parametros)
    salvar(fig, f"{numero:02d}_comparacoes_por_operacao.png")


def fig_altura(linhas, parametros, numero):
    """Altura das árvores após as N inserções, com os limites teóricos."""
    fig, eixos = plt.subplots(1, 2, figsize=(10, 3.8), sharey=True)
    for ax, (cen, titulo) in zip(eixos, CENARIOS):
        ns = []
        for est in ("avl", "rubro_negra"):
            pts = serie(linhas, est, cen, "insercao", "altura")
            plotar(ax, pts, est)
            ns += [n for n, _ in pts]
        if ns:
            xs = sorted(set(ns))
            ax.plot(xs, [math.floor(math.log2(n)) for n in xs],
                    label="mínimo possível = ⌊log₂ N⌋", color="#8a8a8a",
                    linewidth=1.2, linestyle=":")
            ax.plot(xs, [1.44 * math.log2(n + 2) - 1.33 for n in xs],
                    label="limite AVL ≈ 1,44·log₂(N+2)", color="#8a8a8a",
                    linewidth=1.2, linestyle="--")
            ax.plot(xs, [2 * math.log2(n + 1) for n in xs],
                    label="limite RN ≤ 2·log₂(N+1)", color="#8a8a8a",
                    linewidth=1.2, linestyle="-.")
        eixo_n(ax)
        ax.set_title(titulo)
        ax.set_ylim(bottom=0)
    eixos[0].set_ylabel("Altura (arestas)")
    eixos[1].legend(loc="upper left", fontsize=8.5)
    fig.suptitle("Altura das árvores após N inserções", fontweight="bold", y=1.02)
    rodape(fig, parametros)
    salvar(fig, f"{numero:02d}_altura_arvores.png")


def fig_rotacoes(linhas, parametros, numero):
    """Rotações por operação: o 'preço' do balanceamento."""
    ops = [("insercao", "Rotações por inserção"), ("remocao", "Rotações por remoção")]
    fig, eixos = plt.subplots(1, 2, figsize=(10, 3.8))
    for ax, (op, titulo) in zip(eixos, ops):
        for cen, nome_cen in CENARIOS:
            for est in ("avl", "rubro_negra"):
                total_ops = (lambda n: n) if op == "insercao" else (lambda n: n // 2)
                pts = [(n, r / total_ops(n))
                       for n, r in serie(linhas, est, cen, op, "rotacoes")]
                rotulo = f"{ESTILO[est]['label']} ({'aleatória' if cen == 'aleatorio' else 'crescente'})"
                extra = dict(label=rotulo)
                if cen == "ordenado":
                    extra.update(markerfacecolor="white")
                plotar(ax, pts, est, **extra)
        eixo_n(ax)
        ax.set_title(titulo)
        ax.set_ylim(bottom=0)
        ax.set_ylabel("Rotações / operação")
    eixos[0].legend(loc="lower right", fontsize=8.5)
    fig.suptitle("Custo do balanceamento: rotações (rotação dupla conta 2)",
                 fontweight="bold", y=1.02)
    rodape(fig, parametros)
    salvar(fig, f"{numero:02d}_rotacoes.png")


def fig_hash(linhas, parametros, numero):
    """Estado da hash após as inserções: fator de carga e maior lista.
    São grandezas diferentes, por isso ficam em painéis separados."""
    fig, eixos = plt.subplots(1, 2, figsize=(10, 3.8))
    pts_alfa = serie(linhas, "hash", "aleatorio", "insercao", "fator_carga")
    pts_lista = serie(linhas, "hash", "aleatorio", "insercao", "maior_lista")
    plotar(eixos[0], pts_alfa, "hash", label="fator de carga α = n/m")
    plotar(eixos[1], pts_lista, "hash", label="maior lista (balde mais cheio)")
    eixos[0].set_title("Fator de carga após as inserções")
    eixos[0].set_ylabel("α = n / m")
    eixos[1].set_title("Tamanho da maior lista encadeada")
    eixos[1].set_ylabel("Chaves no balde mais cheio")
    for ax in eixos:
        eixo_n(ax)
        ax.set_ylim(bottom=0)
    fig.suptitle("Tabela hash (inserção em ordem aleatória)", fontweight="bold", y=1.02)
    rodape(fig, parametros)
    salvar(fig, f"{numero:02d}_hash_carga.png")


def fig_comparar_hash(padrao, variacao, numero):
    """Hash: configuração padrão x variação do grupo."""
    (par_p, lin_p), (par_v, lin_v) = padrao, variacao
    fig, eixos = plt.subplots(1, 3, figsize=(13, 3.8))
    campos = [("busca_sucesso", "comparacoes", "Comparações / busca com sucesso"),
              ("busca_falha", "comparacoes", "Comparações / busca sem sucesso"),
              ("busca_sucesso", "tempo_ms", "Tempo total da busca com sucesso (ms)")]
    for ax, (op, campo, titulo) in zip(eixos, campos):
        for linhas, nome, estilo in ((lin_p, "padrão", dict(color="#257de0", marker="o", linestyle="-")),
                                      (lin_v, "variação", dict(color="#f47230", marker="s", linestyle="--"))):
            pts = serie(linhas, "hash", "aleatorio", op, campo)
            if campo == "comparacoes":
                pts = [(n, c / n) for n, c in pts]
            if pts:
                xs, ys = zip(*pts)
                ax.plot(xs, ys, label=nome, **estilo)
        eixo_n(ax)
        if campo == "tempo_ms":
            ax.set_yscale("log")
        else:
            ax.set_ylim(bottom=0)
        ax.set_title(titulo, fontsize=10)
    eixos[0].legend(loc="upper left")
    fig.suptitle("Hash: configuração padrão × variação do grupo", fontweight="bold", y=1.03)
    fig.text(0.01, -0.06, "Padrão: " + par_p, fontsize=7.5, color="#666666", va="top")
    fig.text(0.01, -0.11, "Variação: " + par_v, fontsize=7.5, color="#666666", va="top")
    salvar(fig, f"{numero:02d}_hash_padrao_x_variacao.png")


# ---------------------------------------------------------------- tabela
def tabela_resumo(linhas, parametros):
    """Tabela com os números do maior N medido, para usar no relatório."""
    n_max = max(r["n"] for r in linhas)
    os.makedirs(PASTA, exist_ok=True)
    caminho = os.path.join(PASTA, "tabela_resumo.txt")
    with open(caminho, "w", encoding="utf-8") as f:
        f.write(f"Resumo para N = {n_max}   ({parametros})\n")
        f.write(f"log2(N) = {math.log2(n_max):.2f}\n\n")
        for cen, titulo in CENARIOS:
            f.write(f"== {titulo} ==\n")
            f.write(f"{'estrutura':<12} {'operacao':<18} {'tempo(ms)':>10} "
                    f"{'comp/op':>8} {'rot/op':>7} {'altura':>6}\n")
            for est in ESTILO:
                for op in OPERACOES:
                    r = next((x for x in linhas if x["estrutura"] == est and x["cenario"] == cen
                              and x["operacao"] == op and x["n"] == n_max), None)
                    if r is None:
                        continue
                    qtd = n_max // 2 if op == "remocao" else n_max
                    alt = "" if r["altura"] is None else str(r["altura"])
                    f.write(f"{est:<12} {op:<18} {r['tempo_ms']:>10.2f} "
                            f"{r['comparacoes'] / qtd:>8.2f} {r['rotacoes'] / qtd:>7.2f} {alt:>6}\n")
            f.write("\n")
    print("  gerado:", caminho)


# ---------------------------------------------------------------- main
def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    padrao = ler_csv(sys.argv[1])
    parametros, linhas = padrao
    print(f"Lendo {sys.argv[1]} ({len(linhas)} linhas)")

    numero = 1
    for op in OPERACOES:
        fig_tempo(linhas, parametros, op, numero)
        numero += 1
    fig_comparacoes(linhas, parametros, numero); numero += 1
    fig_altura(linhas, parametros, numero); numero += 1
    fig_rotacoes(linhas, parametros, numero); numero += 1
    fig_hash(linhas, parametros, numero); numero += 1
    tabela_resumo(linhas, parametros)

    if len(sys.argv) >= 3:
        variacao = ler_csv(sys.argv[2])
        print(f"Lendo {sys.argv[2]} (variação)")
        fig_comparar_hash(padrao, variacao, numero)


if __name__ == "__main__":
    main()
