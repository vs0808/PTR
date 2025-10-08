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

Decisões:
  - Expressões regulares robustas a espaços e variação de capitalização.
  - Conversão numérica segura com mensagens de erro claras.
  - Saída tabular com colunas na ordem fixa (consistência).
  - Escapes mínimos para LaTeX em campos textuais (Section/Thread).

Uso:
  python3 scripts/stats.py
  python3 scripts/stats.py --format latex
  python3 scripts/stats.py --in outro.txt --out minha_tabela.md
"""

import argparse
import os
import re
from typing import List, Dict

# Regex de cabeçalho e linhas (tolerantes a espaços)
HEADER_RE = re.compile(r"^\[(?P<section>.+?)\]\s+(?P<thread>.+?)\s*$")
TNOM_RE   = re.compile(r"^\s*T_nom\s*\(ms\)\s*:\s*(?P<tnom>[-+0-9.eE]+)\s*$", re.IGNORECASE)
TLINE_RE  = re.compile(
    r"^\s*T\s+mean\s*\(ms\)\s*:\s*(?P<mean>[-+0-9.eE]+)\s*\|\s*std:\s*(?P<std>[-+0-9.eE]+)\s*\|\s*min:\s*(?P<min>[-+0-9.eE]+)\s*\|\s*max:\s*(?P<max>[-+0-9.eE]+)\s*$",
    re.IGNORECASE
)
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

def _safe_float(x: str) -> float:
    """Converte str->float com mensagem de erro contextualizada."""
    try:
        return float(x)
    except Exception:
        raise ValueError(f"Valor numérico inválido em stats.txt: '{x}'")

def parse_stats(path: str) -> List[Dict[str, str]]:
    """Lê o arquivo de estatísticas e retorna lista de dicionários (linhas)."""
    rows: List[Dict[str, str]] = []
    with open(path, "r", encoding="utf-8") as f:
        section = thread = None
        tnom = None
        tvals: Dict[str, str] = {}
        jvals: Dict[str, str] = {}

        def maybe_flush():
            """Fecha e armazena um bloco quando todos os campos obrigatórios existem."""
            nonlocal section, thread, tnom, tvals, jvals
            if section and thread and tnom is not None and tvals and jvals:
                try:
                    rows.append({
                        "Section": section.strip(),
                        "Thread": thread.strip(),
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
                    # Ajuda a localizar blocos incompletos no arquivo
                    raise ValueError(f"Campo faltando no bloco de '{section} / {thread}': {e}")
            # Reseta estado para próximo bloco (ou fim de arquivo)
            section = thread = None
            tnom = None
            tvals = {}
            jvals = {}

        for raw in f:
            line = raw.rstrip("\r\n")
            if not line.strip():
                # linha em branco => fim de bloco atual
                maybe_flush()
                continue

            m = HEADER_RE.match(line)
            if m:
                # novo bloco detectado
                maybe_flush()
                section = m.group("section")
                thread = m.group("thread")
                continue

            m = TNOM_RE.match(line)
            if m:
                tnom = m.group("tnom")
                continue

            m = TLINE_RE.match(line)
            if m:
                tvals = m.groupdict()
                continue

            m = JLINE_RE.match(line)
            if m:
                jvals = m.groupdict()
                continue

        # flush final para último bloco
        maybe_flush()

    return rows

def to_markdown(rows: List[Dict[str, str]]) -> str:
    """Renderiza a tabela em Markdown com cabeçalho e separadores."""
    out = []
    out.append("| " + " | ".join(COLUMNS) + " |")
    out.append("|" + "|".join(["---"] * len(COLUMNS)) + "|")
    for r in rows:
        out.append("| " + " | ".join(r.get(c, "") for c in COLUMNS) + " |")
    return "\n".join(out) + "\n"

def _latex_escape(s: str) -> str:
    """Escapa caracteres problemáticos de LaTeX em campos textuais."""
    rep = {
        "\\": r"\textbackslash{}",
        "&": r"\&",
        "%": r"\%",
        "$": r"\$",
        "#": r"\#",
        "_": r"\_",
        "{": r"\{",
        "}": r"\}",
        "~": r"\textasciitilde{}",
        "^": r"\textasciicircum{}",
    }
    for k, v in rep.items():
        s = s.replace(k, v)
    return s

def to_latex(rows: List[Dict[str, str]]) -> str:
    """Renderiza a tabela em LaTeX (tabular simples, sem pacote específico)."""
    cols = " | ".join(["l"] * len(COLUMNS))
    lines = [r"\begin{tabular}{" + cols + r"}", r"\hline"]
    lines.append(" & ".join(COLUMNS) + r" \\ \hline")
    for r in rows:
        # Escapa apenas textos; os valores numéricos permanecem como estão
        r2 = dict(r)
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
    if not os.path.exists(in_path):
        print(f"Arquivo '{in_path}' não encontrado.")
        raise SystemExit(1)

    try:
        rows = parse_stats(in_path)
    except Exception as e:
        print(f"Erro ao analisar '{in_path}': {e}")
        raise SystemExit(2)

    if not rows:
        print("Nenhum bloco válido foi encontrado em stats.txt.")
        raise SystemExit(3)

    # Seleciona formato e caminho default coerentes
    if args.format == "markdown":
        text = to_markdown(rows)
        out_path = args.out_path or "out/stats_table.md"
    else:
        text = to_latex(rows)
        out_path = args.out_path or "out/stats_table.tex"

    # Garante diretório de saída
    os.makedirs(os.path.dirname(out_path) or ".", exist_ok=True)
    with open(out_path, "w", encoding="utf-8") as f:
        f.write(text)

    print(f"Tabela gerada em: {out_path}")

if __name__ == "__main__":
    main()
