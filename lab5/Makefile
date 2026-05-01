PROG=lab5
SRCS = lab5.c video.c kbc.c timer.c utils.c
.PATH: ${.CURDIR}/../lab2
.PATH: ${.CURDIR}/../lab3
CPPFLAGS += -pedantic -DLCOM_OPTIMIZED -I${.CURDIR}/../lab2 -I${.CURDIR}/../lab3
DPADD += ${LIBLCF}
LDADD += -llcf
.include <minix.lcom.mk>
