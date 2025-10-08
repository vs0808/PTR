#!/usr/bin/env bash
# Script de preparo rápido de ambiente Python para os scripts do projeto.
# Estratégia:
#   - Verifica python3 e o módulo venv (documenta dependência de distro).
#   - Cria .venv se não existir e atualiza pip/setuptools/wheel.
#   - Cria requirements.txt básico se ausente (padrão mínimo para gráficos).
#   - Instala dependências do projeto.
# Uso:
#   bash scripts/setup_venv.sh
# Observações:
#   - 'set -euo pipefail' => falha cedo em erros, variáveis indefinidas e pipes.
#   - Mantém tudo local em .venv (não polui sistema).
set -euo pipefail

# Pasta do venv
VENV_DIR=".venv"

# Checa python3 e venv
if ! command -v python3 >/dev/null 2>&1; then
  echo "Erro: python3 não encontrado. Instale-o e tente novamente."
  exit 1
fi

# Alguns distros exigem pacote python3-venv
if ! python3 -c "import venv" >/dev/null 2>&1; then
  echo "O módulo 'venv' não está disponível."
  echo "Em Debian/Ubuntu: sudo apt-get install -y python3-venv"
  exit 1
fi

# Cria venv se não existir (idempotente)
if [[ ! -d "$VENV_DIR" ]]; then
  echo ">> Criando venv em $VENV_DIR"
  python3 -m venv "$VENV_DIR"
fi

# Atualiza pip/setuptools/wheel (evita problemas de build de wheels)
echo ">> Atualizando pip/setuptools/wheel"
"$VENV_DIR/bin/python" -m pip install --upgrade pip setuptools wheel

# Gera requirements.txt se não existir (mínimo necessário aos scripts Python)
if [[ ! -f requirements.txt ]]; then
  cat > requirements.txt <<'REQ'
pandas>=2.0
matplotlib>=3.7
REQ
  echo ">> Criado requirements.txt padrão"
fi

# Instala deps do projeto
echo ">> Instalando dependências de requirements.txt"
"$VENV_DIR/bin/python" -m pip install -r requirements.txt

echo
echo "Ambiente pronto!"
echo "Ative com: source $VENV_DIR/bin/activate"
echo "Ou use diretamente: $VENV_DIR/bin/python scripts/plot_yf.py"
