.PHONY: help check test build
.DEFAULT_GOAL := help

SHELL_FILES := src/build src/folders test

help: ## List the targets
	@awk 'BEGIN {FS = ":.*## "} /^[a-zA-Z_-]+:.*## / {printf " %-8s %s\n", $$1, $$2}' $(lastword $(MAKEFILE_LIST))

check: ## Lint the shell scripts (shellcheck, shfmt)
	@shellcheck -- $(SHELL_FILES)
	@shfmt -d -- $(SHELL_FILES)

test: ## Run every test
	@bash test

build: ## Make the themes and the release's archive in dist/
	@bash src/build
