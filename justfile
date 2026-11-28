set shell := ["bash", "-euc", "-o", "pipefail"]
set quiet

# --- ANSI Colors ---

blue := '\033[1;34m'
nc := '\033[0m'

# Show available commands
default:
    just --list

# Install the Git hooks
setup:
    prek install

# Lint Markdown and GitHub Actions workflows
lint:
    printf "\n{{ blue }}=== Running Linters ==={{ nc }}\n"
    rumdl check .
    actionlint

# Run every hook against every file, as CI does (for diagnosing hook or CI problems)
ci:
    printf "\n{{ blue }}=== Running All Hooks ==={{ nc }}\n"
    prek run --all-files
    prek run --all-files --hook-stage pre-push
