# Nome do executável
PROG=lab4

# Ficheiros fonte (.c)
# lab4.c e mouse.c devem estar na pasta lab4
# kbc.c, timer.c e utils.c serão procurados nos caminhos definidos em .PATH
SRCS = lab4.c mouse.c kbc.c timer.c utils.c

# Adicionar os caminhos onde o 'make' deve procurar os ficheiros .c que faltam
.PATH: ${.CURDIR}/../lab2
.PATH: ${.CURDIR}/../lab3

# Flags de compilação
# -I adiciona as pastas dos outros labs à procura de ficheiros .h (headers)
CPPFLAGS += -pedantic -D__LCOM_OPTIMIZED__ -I${.CURDIR}/../lab2 -I${.CURDIR}/../lab3

# Bibliotecas da LCF
DPADD += ${LIBLCF}
LDADD += -llcf

# Incluir as regras de compilação da LCOM
.include <minix.lcom.mk>
