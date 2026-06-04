PROG = proj
SRCS = proj.c game.c game_target.c game_render.c \
    render_cursor.c render_target.c render_hud.c \
    render_menu.c render_gameover.c render_pause.c \
    render_xpm.c \
    font.c rtc.c timer.c utils.c video.c mouse.c kbc.c

.PATH: ${.CURDIR}/../lab1
.PATH: ${.CURDIR}/../lab2
.PATH: ${.CURDIR}/../lab3
.PATH: ${.CURDIR}/../lab4
.PATH: ${.CURDIR}/../lab5

CPPFLAGS += -pedantic -DLCOM_OPTIMIZED \
    -I${.CURDIR} \
    -I${.CURDIR}/../lab1 \
    -I${.CURDIR}/../lab2 \
    -I${.CURDIR}/../lab3 \
    -I${.CURDIR}/../lab4 \
    -I${.CURDIR}/../lab5

DPADD += ${LIBLCF}
LDADD += -llcf

.include <minix.lcom.mk>
