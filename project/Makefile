PROG = proj
SRCS = proj.c game.c font.c rtc.c video.c mouse.c kbc.c timer.c utils.c

.PATH: ${.CURDIR}/../lab2
.PATH: ${.CURDIR}/../lab3
.PATH: ${.CURDIR}/../lab4
.PATH: ${.CURDIR}/../lab5

CPPFLAGS += -pedantic -DLCOM_OPTIMIZED \
    -I${.CURDIR} \
    -I${.CURDIR}/../lab2 \
    -I${.CURDIR}/../lab3 \
    -I${.CURDIR}/../lab4 \
    -I${.CURDIR}/../lab5

DPADD += ${LIBLCF}
LDADD += -llcf

.include <minix.lcom.mk>
