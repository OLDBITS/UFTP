# Etapas do UFTP

| # | Etapa | Entrega | Status |
|---|---|---|---|
| 0 | Ambiente de compilação | Projeto independente em `C:\FTP\UFTP`, MAKE/CC/LINK.BAT, detecção da TCP/IP UNAPI via EXTBIO | **Feito**: compila e roda no openMSX (10/10/2026) |
| 1 | Protótipo da UI: tela de abertura | Logo "UFTP" em maiúsculas retas (desenho próprio, estilo FIGlet bold) com destaque via BLINK, versão, status da UNAPI | **Feito**: testado no CIEL Expert Turbo (openMSX); teste em hardware real em andamento |
| 2 | **Protótipo dos painéis** | Layout estilo Midnight Commander com dados fictícios: dois painéis, cabeçalhos, barra de seleção (BLINK), troca de painel (TAB), barra de teclas F1–F10, linha de status | **Feito** e conferido no emulador em 11/10/2026: textos em inglês, janela branco/preto, destaque laranja |
| 3 | Painel local | Listagem real do MSX-DOS 2 (`_FFIRST`/`_FNEXT`), entrar e sair de pastas, troca de drive, tamanhos e datas | Próxima |
| 4 | Camada UNAPI | Descoberta, chamada inter-slot (asm para IX e RAM helper), `GET_CAPAB`, DNS, TCP open/send/rcv/close, `TCPIP_WAIT` | Pendente (precisa de hardware real ou emulador com rede) |
| 5 | Protocolo FTP: controle | Diálogo de conexão, USER/PASS, PWD, CWD, PASV, LIST; parser do LIST para o painel remoto | Pendente |
| 6 | Transferências | RETR/STOR (F5 copiar entre painéis), barra de progresso, cancelar com ABOR, modo binário (TYPE I) | Pendente |
| 7 | Operações extras | MKD (F7), DELE (F8), renomear (F6: RNFR/RNTO), favoritos/configuração em arquivo | Pendente |
| 8 | Polimento | Mensagens de erro, testes em hardware real (várias pilhas UNAPI), tamanho do .COM | Pendente |

## Executável

- O `MAKE.BAT` e o `LINK.BAT` terminam com `COPY UFTP.COM ..\`: o executável sai em `SRC\` e é copiado para a raiz `C:\FTP\UFTP` (decisão do usuário, 10/10/2026). O `UFTP.COM` não depende de nenhum outro arquivo. Versão de 11/10/2026: 10.144 bytes.
- **Não guardar arquivos grandes dentro de `C:\FTP\UFTP`** (capturas, documentos): no openMSX a pasta vira um disquete de 720 KB e o MAKE para com "disk full". Aconteceu com um PNG de 223 KB em 10/10/2026.

## Idioma

- Todo o texto do programa em inglês (ver `claude/decisoes-projeto.md`).

## Etapa 1: detalhes

- Módulos: `UFTP.C` (principal, `tcpcnt`), `UI.C`/`UI.H` (tela), `SPLASH.C` (abertura), `BLINK.MAC` (destaque), `BLINKD.C` (só declaração de `Blink` para o FPC).
- `scinit()`: SCREEN 0 com 80 colunas, cores 15/4 (branco sobre azul), cursor escondido, sem teclas de função, blink fixo (R#13=F0h).
- Logo (50 × 8, traço de 3 colunas):
```
███    ███   ██████████   ███████████   █████████▄
███    ███   ███              ███       ███    ███
███    ███   ███              ███       ███    ███
███    ███   ████████         ███       █████████▀
███    ███   ███              ███       ███
███    ███   ███              ███       ███
███    ███   ███              ███       ███
▀████████▀   ███              ███       ███
```
- Layout (linhas a partir de 0): logo nas linhas 2–9, coluna 15; "FTP client for MSX2 - TCP/IP UNAPI" na 12; "Version 0.1 (prototype)" na 13; status UNAPI na 16; "Press any key" na 22.

## Etapa 2: detalhes

- Novo módulo `PANEL.C` (`pnloop` e funções `pn*`). `UFTP.C`: abertura → tecla → `pnloop()` → `scdone()`.
- **Layout (80 × 24):**
  - linha 0: barra de menu (`Left File Command Options Right`, "UFTP 0.1"), toda destacada;
  - linhas 1–21: dois painéis de 40 colunas (moldura dupla). Linha 1 = moldura com o caminho no meio (destacado no painel ativo); 2 = cabeçalho; 3–18 = lista (16 linhas); 19 = separador; 20 = nome e tamanho do item selecionado; 21 = moldura com o espaço livre (" 263K free ");
  - colunas dentro do painel: Name 14 │ Size 8 │ Date 8 │ Time 5. Pastas com "/" na frente; `UP--DIR` para "..", `<DIR>` para pastas;
  - linha 22: linha de comando / mensagens;
  - linha 23: teclas `1Help 2Menu 3View 4Edit 5Copy 6RenMov 7Mkdir 8Delete 9Connect 10Quit` (rótulos destacados).
- **Cores (decisões do usuário, 10/10/2026):**
  - **Janela de arquivos: texto branco (R=7 G=7 B=7) sobre fundo preto (R=0 G=0 B=0).** Cores 15 e 1 da paleta, redefinidas explicitamente ao entrar nos painéis (`setpal`) e aplicadas com `settxt(C_PTXT, C_PBAK)`, que também pinta a borda de preto.
  - **Destaque preto sobre laranja (R=7 G=5 B=0) em tudo:** menu, teclas de função e barra de seleção. Cor 13 da paleta = laranja; `HI_BAR` = 1Dh (preto 1 sobre 13).
  - O SCREEN 0 de 80 colunas só tem **dois pares de cores para a tela toda**: o normal (R#7) e o de destaque (atributo blink, R#12). Por isso o branco/preto vale também para a linha de comando e as molduras, e o laranja vale para todo destaque. Cores diferentes por região exigiriam trocar registros no meio da tela por interrupção de linha.
  - A paleta e as cores originais voltam na saída (`screen()` reinicia a paleta no MSX2; `color()` volta às cores salvas).
  - Abertura continua branco sobre azul com a logo amarela (`HI_LOGO` = B4h).
- **Teclas:** cima/baixo movem a barra (com rolagem), HOME vai ao início, TAB/esquerda/direita trocam de painel, RETURN mostra mensagem, F1–F9 mostram "not implemented yet", F10 ou ESC saem.
  - F1–F10 são redefinidas na entrada (FNKSTR, F87Fh) para gerar um só código, F1h a FAh (`K_F1`...`K_F10`); o texto original é restaurado na saída. F6–F10 = SHIFT+F1–F5 no teclado do MSX.
- **Escrita direto na VRAM:** `prtat`/`fillch`/`clrscr` escrevem na tabela de nomes (TXTNAM) com `ldirvm`/`filvrm`. É rápido, não mexe no cursor e não rola a tela ao escrever na última coluna da última linha (o que aconteceria com CHPUT).
- **Molduras redefinidas** nos códigos C0h–CDh (padrões 6×8 em `UI.C`), como os blocos da logo (DBh, DCh, DFh). Nomes de arquivo com bytes nessa faixa apareceriam como moldura; tratar mais tarde (ex.: trocar por "?").
- Dados fictícios: 19 itens à esquerda (`B:\SRC`) e 22 à direita (`ftp.example.com:/pub/msx`), para testar a rolagem.
- Teste no openMSX: tela, rolagem da lista esquerda até o fim, TAB, movimento no painel direito, F5 e saída com ESC (volta ao `B:\SRC>` em 40 colunas) funcionaram.

## Lições (testes no openMSX)

- **No MSX-DOS 2, um programa que termina com erro interrompe o .BAT.** Qualquer aviso do FPC para o MAKE inteiro. Por isso:
  - `BLINKD.C` declara `Blink` para o FPC (o CF gera `BLINKD.TCO`).
  - O FPC sempre recebe todos os .TCO: `FPC MLIB LIB UFTP UI SPLASH PANEL BLINKD` (também no `CC.BAT`). Módulo novo entra nessa lista e na linha do L80.
- **Tipos para o FPC:** constantes `TRUE`/`FALSE` e números são `int`; constantes de caractere (`' '`) são `char`. Parâmetro que recebe `TRUE`/`FALSE` deve ser `int`; parâmetro que recebe `' '` deve ser `char`.
- **Todo módulo precisa das declarações das funções que usa** (o CF recusa função não declarada, e `NAT` só existe em `MSXBIOS.H`). Módulos de tela usam só `UI.H`; o acesso à VRAM e ao VDP fica em `UI.C`.
- **Em 80 colunas a tabela de padrões fica em 1000h**, mas a variável TXTCGP (F3B7h) continua com o valor de 40 colunas. O endereço certo vem do registro 4 do VDP: `(RG4SAV & 3Fh) × 800h` (RG4SAV = F3E3h). Na etapa 1 a logo parecia certa só porque a fonte brasileira já tem blocos em DBh.
- `setplt(cor, grb)` da GLIB: `grb` = G×256 + R×16 + B (cada um de 0 a 7).
- L80 avisa `%Mult. Def. Global RETREG` (existe em CLIB e em MLIB). É inofensivo neste programa.
- **Bug conhecido do openMSX (confirmado pelo usuário):** as mensagens de erro do MSX-DOS 2 aparecem em japonês (ilegíveis) com a ROM `msxdos2`. Para descobrir um erro, rodar o comando isolado; para ler a saída do compilador, `puts [get_screen]` no console do openMSX.
- No openMSX: `type_via_keybuf` (e não `type`) para digitar comandos e teclas (ex.: `type_via_keybuf \x1f` = seta para baixo).
- A extensão `Microsol_CDX-2` do openMSX tem só um drive; foi criada `Microsol_CDX-2_2D` (dois drives) em `Documentos\openMSX\share\extensions` (cópia em `EMU\CDX2_2D.XML`).
- Para rodar de dentro do openMSX: console (F10) → `source C:/FTP/UFTP/EMU/INICIA.TCL`. Por fora: `EMU\RODAR.CMD EXPERT`. A compilação completa leva alguns minutos em velocidade máxima; o `UFTP.TCL` espera até 15 minutos pelo `UFTP.COM`.
- Na gravação de arquivos para o PC, regravar o mesmo arquivo em seguida às vezes deixou a versão antiga; conferir sempre depois de gravar.
