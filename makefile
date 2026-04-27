# MAKEFILE
# Makefile simples para as instruções de compilação do programa

CC ?= gcc
CFLAGS ?= -Wall -Wextra -O2 -std=c11
TARGET = geoshot
SRC = main.c

PREFIX ?= /usr/local
BINDIR = $(PREFIX)/bin

CFLAGS += $(shell pkg-config --cflags libexif)
LIBS = -lm $(shell pkg-config --libs libexif)

.PHONY: all install uninstall clean run help

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LIBS)

install: $(TARGET)
	cp $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)
	chmod 755 $(DESTDIR)$(BINDIR)/$(TARGET)
	@echo "Instalado: $(BINDIR)/$(TARGET)"

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	@echo "Removido: $(BINDIR)/$(TARGET)"

clean:
	rm -f $(TARGET) *.o core

run: $(TARGET)
	./$(TARGET)

help:
	@echo "Uso: make [alvo]"
	@echo ""
	@echo "Alvos:"
	@echo "  all        Compila o projeto (padrão)"
	@echo "  install    Instala o binário em $(BINDIR)"
	@echo "  uninstall  Remove o binário de $(BINDIR)"
	@echo "  clean      Remove binários e arquivos temporários"
	@echo "  run        Compila e executa"
	@echo "  help       Exibe esta mensagem"
	@echo ""
	@echo "Variáveis:"
	@echo "  CC         Compilador:       $(CC)"
	@echo "  CFLAGS     Flags:            $(CFLAGS)"
	@echo "  LIBS       Bibliotecas:      $(LIBS)"
	@echo "  PREFIX     Prefixo:          $(PREFIX)"
	@echo "  BINDIR     Instalação:       $(BINDIR)"