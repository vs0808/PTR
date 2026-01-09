"""
scripts/stats.py 

Objetivo:
  - Ler 'out/stats.txt' (emitido por log_write_stats no C) e consolidar em tabela.
  - Suporta saída Markdown (default) ou LaTeX (para relatórios acadêmicos).

Formato esperado de cada bloco no stats.txt:
  [<Section>] <Thread>
    T_nom (ms):    <tnom>
    T mean (ms):   <mean> | std: <std> | min: <min> | max: <max>
    J mean (ms):   <mean> | std: <std> | min: <min> | max: <max>
"""

import argparse
import os
import re
from typing import List, Dict

# Regex de cabeçalho e linhas (tolerantes a espaços)
# Exemplo de header: [SEM CARGA] Robot (30 ms)
HEADER_RE = re.compile(r"^\[(?P<section>.+?)\]\s+(?P<thread>.+?)\s*$")
# Linha com T_nom (período nominal em ms).
TNOM_RE   = re.compile(r"^\s*T_nom\s*\(ms\)\s*:\s*(?P<tnom>[-+0-9.eE]+)\s*$", re.IGNORECASE)
# Linha com estatísticas de período T (mean, std, min, max).
TLINE_RE  = re.compile(
    r"^\s*T\s+mean\s*\(ms\)\s*:\s*(?P<mean>[-+0-9.eE]+)\s*\|\s*std:\s*(?P<std>[-+0-9.eE]+)\s*\|\s*min:\s*(?P<min>[-+0-9.eE]+)\s*\|\s*max:\s*(?P<max>[-+0-9.eE]+)\s*$",
    re.IGNORECASE
)
# Linha com estatísticas de jitter J (mean, std, min, max).
JLINE_RE  = re.compile(
    r"^\s*J\s+mean\s*\(ms\)\s*:\s*(?P<mean>[-+0-9.eE]+)\s*\|\s*std:\s*(?P<std>[-+0-9.eE]+)\s*\|\s*min:\s*(?P<min>[-+0-9.eE]+)\s*\|\s*max:\s*(?P<max>[-+0-9.eE]+)\s*$",
    re.IGNORECASE
)

# Ordem de colunas consolidada (mantida igual em todas as saídas)
COLUMNS = [
    "Section", "Thread",
    "T_nom_ms", "T_mean_ms", "T_std_ms", "T_min_ms", "T_max_ms",
    "J_mean_ms", "J_std_ms", "J_min_ms", "J_max_ms"
]

# Converte string para float, gerando erro mais amigável em caso de falha.
def _safe_float(x: str) -> float:
    try:
        return float(x)
    except Exception:
        raise ValueError(f"Valor numérico inválido em stats.txt: '{x}'")

# Faz o parsing de stats.txt e retorna uma lista de dicionários (linhas consolidadas).
def parse_stats(path: str) -> List[Dict[str, str]]:
    rows: List[Dict[str, str]] = []
    with open(path, "r", encoding="utf-8") as f:
        section = thread = None
        tnom = None
        tvals: Dict[str, str] = {}
        jvals: Dict[str, str] = {}

        # Função interna para "fechar" um bloco quando encontramos linha em branco ou novo cabeçalho.
        def maybe_flush():
            nonlocal section, thread, tnom, tvals, jvals
            if section and thread and tnom is not None and tvals and jvals:
                try:
                    rows.append({
                        "Section":  section.strip(),
                        "Thread":   thread.strip(),
                        "T_nom_ms": f"{_safe_float(tnom):.3f}",
                        "T_mean_ms": f"{_safe_float(tvals['mean']):.6f}",
                        "T_std_ms":  f"{_safe_float(tvals['std']):.6f}",
                        "T_min_ms":  f"{_safe_float(tvals['min']):.6f}",
                        "T_max_ms":  f"{_safe_float(tvals['max']):.6f}",
                        "J_mean_ms": f"{_safe_float(jvals['mean']):.6f}",
                        "J_std_ms":  f"{_safe_float(jvals['std']):.6f}",
                        "J_min_ms":  f"{_safe_float(jvals['min']):.6f}",
                        "J_max_ms":  f"{_safe_float(jvals['max']):.6f}",
                    })
                except KeyError as e:
                    # Caso falte algum campo esperado nas linhas de T ou J.
                    raise ValueError(f"Campo faltando no bloco de '{section} / {thread}': {e}")
            # Reseta o estado para o próximo bloco.
            section = thread = None
            tnom = None
            tvals = {}
            jvals = {}

        for raw in f:
            line = raw.rstrip("\r\n")
            # Linha em branco separa blocos: tenta fechar o bloco atual.
            if not line.strip():
                maybe_flush()
                continue

            # Cabeçalho do bloco: [Section] Thread
            m = HEADER_RE.match(line)
            if m:
                maybe_flush()
                section = m.group("section")
                thread = m.group("thread")
                continue

            # Linha de T_nom.
            m = TNOM_RE.match(line)
            if m:
                tnom = m.group("tnom")
                continue

            # Linha com estatísticas de T.
            m = TLINE_RE.match(line)
            if m:
                tvals = m.groupdict()
                continue

            # Linha com estatísticas de J.
            m = JLINE_RE.match(line)
            if m:
                jvals = m.groupdict()
                continue

        # Garante flush do último bloco (caso o arquivo não termine com linha em branco).
        maybe_flush()

    return rows

# Converte a lista de linhas (rows) em tabela Markdown.
def to_markdown(rows: List[Dict[str, str]]) -> str:
    out = []
    # Cabeçalho da tabela.
    out.append("| " + " | ".join(COLUMNS) + " |")
    out.append("|" + "|".join(["---"] * len(COLUMNS)) + "|")
    # Cada linha da tabela em Markdown.
    for r in rows:
        out.append("| " + " | ".join(r.get(c, "") for c in COLUMNS) + " |")
    return "\n".join(out) + "\n"

# Faz escape de caracteres especiais para uso em LaTeX.
def _latex_escape(s: str) -> str:
    rep = {
        "\\": r"\textbackslash{}",
        "&":  r"\&",
        "%":  r"\%",
        "$":  r"\$",
        "#":  r"\#",
        "_":  r"\_",
        "{":  r"\{",
        "}":  r"\}",
        "~":  r"\textasciitilde{}",
        "^":  r"\textasciicircum{}",
    }
    for k, v in rep.items():
        s = s.replace(k, v)
    return s

# Converte a lista de linhas (rows) em tabela LaTeX (tabular simples).
def to_latex(rows: List[Dict[str, str]]) -> str:
    # Define todas as colunas como alinhamento 'l' (left).
    cols = " | ".join(["l"] * len(COLUMNS))
    lines = [r"\begin{tabular}{" + cols + r"}", r"\hline"]

    # Cabeçalho com nomes das colunas (com escape para LaTeX).
    header_cols = [_latex_escape(c) for c in COLUMNS]
    lines.append(" & ".join(header_cols) + r" \\ \hline")

    for r in rows:
        r2 = dict(r)
        # Faz escape somente de campos textuais (Section, Thread).
        r2["Section"] = _latex_escape(r2.get("Section", ""))
        r2["Thread"]  = _latex_escape(r2.get("Thread", ""))
        lines.append(" & ".join(r2.get(c, "") for c in COLUMNS) + r" \\")
    lines.append(r"\hline")
    lines.append(r"\end{tabular}")
    return "\n".join(lines) + "\n"

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--in", dest="in_path", default="out/stats.txt",
                    help="arquivo de entrada (padrão: out/stats.txt)")
    ap.add_argument("--format", choices=["markdown", "latex"], default="markdown",
                    help="formato de saída (padrão: markdown)")
    ap.add_argument("--out", dest="out_path", default=None,
                    help="arquivo de saída (padrão: out/stats_table.md ou .tex)")
    args = ap.parse_args()

    in_path = args.in_path
    # Verifica se stats.txt (ou arquivo indicado) existe.
    if not os.path.exists(in_path):
        print(f"Arquivo '{in_path}' não encontrado.")
        raise SystemExit(1)

    # Faz o parsing e trata erros de formato ou valores inválidos.
    try:
        rows = parse_stats(in_path)
    except Exception as e:
        print(f"Erro ao analisar '{in_path}': {e}")
        raise SystemExit(2)

    if not rows:
        print("Nenhum bloco válido foi encontrado em stats.txt.")
        raise SystemExit(3)

    # Gera texto em Markdown ou LaTeX, de acordo com a opção.
    if args.format == "markdown":
        text = to_markdown(rows)
        out_path = args.out_path or "out/stats_table.md"
    else:
        text = to_latex(rows)
        out_path = args.out_path or "out/stats_table.tex"

    # Garante diretório de saída e grava o arquivo final.
    os.makedirs(os.path.dirname(out_path) or ".", exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(text)

    print(f"Tabela gerada em: {out_path}")

if __name__ == "__main__":
    main()
