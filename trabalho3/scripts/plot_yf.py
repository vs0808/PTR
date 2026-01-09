"""
scripts/plot_yf.py (lab3)
Objetivo:
  - Ler 'out/robot.csv' (t, v, omega, yfx, yfy, theta) e 'out/refs.csv' (t, xref, yref, ymx, ymy, v1, v2)
  - Produzir:
      • out/trajetoria_vs_ref.png  — y_f (yfx,yfy) sobreposto a (xref,yref) com eixos iguais
      • out/theta_vs_t.png         — evolução do heading theta (rad) vs tempo
Uso:
  python3 scripts/plot_yf.py --robot out/robot.csv --refs out/refs.csv --outdir out
"""

import argparse
import os
import sys
import pandas as pd
import matplotlib.pyplot as plt

# Colunas esperadas no CSV do robô (robot.csv) — saída do programa em C.
ROBOT_COLS = ["t_s", "v", "omega", "yfx", "yfy", "theta"]
# Colunas esperadas no CSV de referências (refs.csv) — gerado pela UI/Logger.
REFS_COLS  = ["t_s", "xref", "yref", "ymx", "ymy", "v1", "v2"]

# Garante que as colunas de interesse sejam numéricas (coerce transforma inválidos em NaN).
def _ensure_numeric(df, cols):
    for c in cols:
        df[c] = pd.to_numeric(df[c], errors="coerce")
    return df

# Lê um CSV garantindo presença das colunas, ordena por tempo e remove duplicatas.
def _read_or_die(path, cols):
    if not os.path.exists(path):
        print(f"Arquivo '{path}' não encontrado.")
        sys.exit(1)
    df = pd.read_csv(path)
    if not set(cols).issubset(df.columns):
        print(f"CSV '{path}' não contém as colunas esperadas: {', '.join(cols)}")
        sys.exit(2)
    # Converte para numérico, remove linhas inválidas e garante ordenação por tempo (primeira coluna).
    df = _ensure_numeric(df, cols).dropna(subset=cols)
    df = df.sort_values(cols[0]).drop_duplicates(subset=[cols[0]]).reset_index(drop=True)
    return df

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--robot", default="out/robot.csv", help="CSV com t_s,v,omega,yfx,yfy,theta")
    ap.add_argument("--refs",  default="out/refs.csv",  help="CSV com t_s,xref,yref,ymx,ymy,v1,v2")
    ap.add_argument("--outdir", default="out", help="Diretório de saída")
    args = ap.parse_args()

    # Garante que o diretório de saída exista.
    os.makedirs(args.outdir, exist_ok=True)

    # Lê dados do robô e das referências, com validações.
    dfR = _read_or_die(args.robot, ROBOT_COLS)
    dfF = _read_or_die(args.refs,  REFS_COLS)

    # Junta por tempo aproximado (t_s). Como ambos vêm de periodics diferentes,
    # fazemos merge por vizinho mais próximo via reindex+interpolate.
    dfF_idx = dfF.set_index("t_s")
    dfF_res = dfF_idx.reindex(dfF_idx.index.union(dfR["t_s"])).sort_index().interpolate(method="nearest", limit_direction="both")
    dfF_res = dfF_res.loc[dfR["t_s"]].reset_index().rename(columns={"index":"t_s"})

    # --- Figura 1: trajetória real vs referência ---
    plt.figure()
    # Curva da trajetória real do ponto frontal (y_f).
    plt.plot(dfR["yfx"], dfR["yfy"], linestyle="-", label="y_f (robô)")
    # Curva da referência (xref,yref) reamostrada nos tempos do robô.
    plt.plot(dfF_res["xref"], dfF_res["yref"], linestyle="--", label="referência (xref,yref)")
    plt.xlabel("x (m)")
    plt.ylabel("y (m)")
    plt.title("Trajetória: y_f vs referência")
    plt.axis("equal")  # Mantém a mesma escala em x e y para não distorcer a trajetória.
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    f1 = os.path.join(args.outdir, "trajetoria_vs_ref.png")
    plt.savefig(f1, dpi=150)
    plt.close()

    # --- Figura 2: theta vs tempo ---
    plt.figure()
    # Evolução temporal do heading theta do robô.
    plt.plot(dfR["t_s"], dfR["theta"], linestyle="-", label="theta (rad)")
    plt.xlabel("tempo (s)")
    plt.ylabel("theta (rad)")
    plt.title("Evolução do heading")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    f2 = os.path.join(args.outdir, "theta_vs_t.png")
    plt.savefig(f2, dpi=150)
    plt.close()

    print(f"Gráficos salvos em {f1} e {f2}")

if __name__ == "__main__":
    main()
