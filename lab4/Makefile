PROG=lab4

SRCS = lab4.c mouse.c kbc.c timer.c utils.c

.PATH: ${.CURDIR}/../lab2
.PATH: ${.CURDIR}/../lab3

CPPFLAGS += -pedantic -D__LCOM_OPTIMIZED__ -I${.CURDIR}/../lab2 -I${.CURDIR}/../lab3

DPADD += ${LIBLCF}
LDADD += -llcf

.include <minix.lcom.mk>
