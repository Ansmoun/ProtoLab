# Makefile raíz de ProtoLab — verificación global (gci, F0 #3).
# Uso: make verify          (todos los módulos, reporte determinista)
#      make verify-asan     (test + asan donde exista)
#      make verify-solo m=X (un solo módulo, uso del auditor)

verify:
	sh modulos/gci/verify.sh

verify-asan:
	sh modulos/gci/verify.sh --asan

verify-solo:
	sh modulos/gci/verify.sh --solo $(m)

.PHONY: verify verify-asan verify-solo
