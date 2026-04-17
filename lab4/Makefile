# Nome do programa final (o executável)
PROG=lab4

# Todos os teus ficheiros de código fonte separados por espaços
SRCS = lab4.c mouse.c kbc.c timer.c utils.c

# Flags de compilação (Standard LCOM)
CPPFLAGS += -pedantic -D__LCOM_OPTIMIZED__

# Bibliotecas da framework (LCF)
DPADD += ${LIBLCF}
LDADD += -llcf

# Incluir as regras mágicas da framework de LCOM
.include <minix.lcom.mk>
