# Decisões do projeto: cliente FTP MSX (UNAPI)

## Máquina-alvo

- **MSX2 ou superior** (MSX2, MSX2+, turbo R), por causa do modo texto de **80 colunas**, que é o padrão da interface. MSX1 não é suportado.
- Sistema: MSX-DOS 2 (ou Nextor).

## Idioma

- **Todo o texto que aparece no `UFTP.COM` é em inglês** (decisão do usuário, 10/10/2026): tela de abertura, menu, cabeçalhos, teclas de função e mensagens. Texto sempre em ASCII puro (sem acentos), porque os conjuntos de caracteres do MSX variam.
- Comentários do código e documentação do projeto continuam em português.
- Rótulos atuais:
  - barra de menu: `File  Command  Options  Help` à esquerda; à direita `dd/mm/aaaa - hh:mmam | UFTP 0.3` (Ajustes #1, ver `claude/ajustes-1.md`);
  - cabeçalho dos painéis: `Name │ Size │ Date │ Time`; ".." aparece como `UP--DIR`, pastas como `<DIR>`; rodapé ` 162K free ` (espaço livre real do drive, em K ou M);
  - teclas (Ajustes #1): só cinco na tela. Sem SHIFT `F1 Help  F2 Menu  F3 Make DIR  F4 Delete  F5 Copy`; com SHIFT `F6 Move  F7 Rename  F8 View (NI)  F9 Disconnect  F10 Quit` (mapa da 1.7; NI = nao implementado). A troca de drive (que foi a F2 na etapa 3) está em File > Change drive;
  - abertura: `FTP client for MSX2 - TCP/IP UNAPI`, `Version 0.3 (prototype)`, `Press any key (5s)` com contagem, `TCP/IP UNAPI implementations found: n` / `No TCP/IP UNAPI implementation found` / `No UNAPI installed (EXTBIO not set)`, `Press any key`;
  - confirmação: `Quit UFTP? (Y/N)` (F10, ESC e File > Quit);
  - mensagens do painel local: `Drive letter (ESC cancels): `, `Reading drive X: ...`, `Invalid drive`, `Drive: local panel only`, `Cannot change directory`, `Too many files: showing the first 255`, `File NOME (View/Copy: not implemented yet)`, `Remote panel: not connected (prototype)`.

## Pastas e estrutura

- **Raiz do projeto:** `C:\FTP\UFTP`. O projeto é **independente**: contém compilador, bibliotecas e cabeçalhos, para manutenção direta num MSX2 real com MSX-DOS 2.
- Estrutura (nomes 8.3, texto com CR+LF):
  - `BIN\`: CF, CG, FPC (MSX-C 1.20), M80, L80 e **DRLINK** (ver "Ligador" abaixo)
  - `INCLUDE\`: cabeçalhos padrão + MSXBIOS.H, CURSES.H, GLIB.H, MATH.H
  - `SRC\`: código do programa e pasta de compilação. Também contém CK/CLIB/CRUN/CEND/MLIB.REL e LIB.TCO/MLIB.TCO, porque M80 e L80 são programas CP/M (acesso por FCB) e só acham arquivos na pasta atual.
    - `MAKE.BAT` (tudo), `CC.BAT nome` (um módulo C) e `LINK.BAT` (só a ligação). MAKE e LINK copiam o `UFTP.COM` para a raiz do projeto.
  - `UFTP.COM` (raiz): último executável gerado.
  - `UFTP.CFG` (ao lado do `UFTP.COM` que estiver rodando): configuração e favoritos, criado pelo programa. **Contém senhas em texto puro.**
  - `LIBSRC\`: fontes e módulos separados das bibliotecas (manutenção)
    - `LIBSRC\BLINKC\`: rotina BLINK original (The MSX Maniac, domínio público, 1993)
  - `EMU\`: `RODAR.CMD`, `INICIA.TCL`, `UFTP.TCL` e `CDX2_2D.XML` para compilar e rodar no openMSX (ver abaixo)
  - `ENV.BAT` (raiz): `ENV caminho` acrescenta `caminho\BIN` ao PATH e define `INCLUDE=caminho\INCLUDE\`. Ex.: `ENV A:\UFTP` (projeto numa pasta) ou `ENV C:` (projeto na raiz do drive).
  - `LEIAME.TXT`: instruções
- **Dentro de `C:\FTP\UFTP` só o que o MSX precisa:** no emulador a pasta vira um disquete de 720 KB; arquivos grandes (capturas, documentos) fazem o MAKE parar com "disk full".
- Código para herdar de outros programas: colocar fora do projeto (sugestão `C:\FTP\HERDADO`) e trazer para `SRC\` só as partes usadas.
- Origem do compilador: `C:\FTP\OPL4PLAY\MSX-C_1.20` (projeto MULTI PLAYER OPL4). Documentação de referência: `C:\FTP\OPL4PLAY\Info_Library`.
- `MLIB.REL` reúne msxbios + curses + glib + math (os mesmos módulos que estão separados em `LIBSRC\`).

## Ligador (LINK-80 / DRLINK)

- **Decisão do usuário (16/10/2026): a compilação e a ligação devem rodar no MSX, sem depender do PC.** O `ul80` (pip `um80`, no PC) foi solução provisória da versão 1.0.
- O **L80** (Microsoft) monta o programa inteiro na memória e dá `?Out of memory` a partir de cerca de 45 KB (versão 1.0).
- **`BIN\DRLINK.COM`** = `LINK.COM` 1.31 da Digital Research (LINK-80, "COPYRIGHT (C) 1980 DIGITAL RESEARCH"), 15.744 bytes. Usa arquivos temporários em disco, por isso não tem o limite do L80. Lê os mesmos `.REL` do M80/MSX-C.
  - Colocado pelo usuário em 16/10/2026, extraído do `sysutils.pma` do CP/M do Commodore 128 (mirror do zimmers.net: `pub/cpm/sys/c128/system/sysutils.pma`). Outra fonte: The Unofficial CP/M Web Site (www.cpm.z80.de), binários da Digital Research.
  - **Renomeado para `DRLINK`** porque um `LINK.COM` no PATH perderia para o `LINK.BAT` da pasta `SRC` (o MSX-DOS procura primeiro na pasta atual).
  - Situação: ainda não testado. Plano: ligar a 0.10 com ele e comparar com o resultado do L80; depois passar o `MAKE.BAT` e o `LINK.BAT` para o DRLINK.

## Emulação (openMSX 21.0)

- Instalado em `C:\Program Files\openMSX`; dados do usuário em `Documentos\openMSX`.
- **Configuração padrão (decisão do usuário, 15/10/2026): Sanyo PHC-70FD2 (MSX2+) + `SunriseIDE_Nextor` + `ram1mb`**, com a imagem de HD do usuário **`C:\FTP\hd4gmsx.dsk`** (4 GB, uma partição, dá boot sozinha) no mestre da IDE.
  - Letras de drive nessa configuração: **A: = partição do HD** (boot), **B: inválido**, **C: = projeto** (`C:\FTP\UFTP` montado no primeiro drive de disquete). Conferido no emulador.
  - O `AUTOEXEC.BAT` do HD mostra "Setting MSX-C Environment / Usage: cenv <d>" e termina no prompt `A:\>`. O HD tem seu próprio ambiente MSX-C (`CENV`); o projeto usa o seu, via `ENV C:`.
  - A imagem só pode ser trocada com o MSX desligado: `set power off; hda <arquivo>; set power on`. Na primeira vez o openMSX calcula o hash da imagem de 4 GB (cerca de 1,5 minuto).
  - A tela do Sanyo é japonesa (barra invertida aparece como ¥); os blocos e molduras redefinidos pelo UFTP saem certos.
- Configurações alternativas, com boot pela pasta **`MSXDOS244`** (MSXDOS2.SYS + COMMAND2.COM 2.44), que precisa ficar **ao lado** do projeto (`C:\FTP\MSXDOS244`): A: = MSXDOS244, B: = projeto.
  - `EXPERT`: **CIEL_Expert-Turbo** (MSX2+ brasileiro, teclado e caracteres BR, sem drive) + `Microsol_CDX-2_2D` (interface de disco brasileira, versão com dois drives criada em `Documentos\openMSX\share\extensions`) + `msxdos2`.
  - `NMS`: **Philips_NMS_8245** (MSX2, drive interno) + `msxdos2`.
  - Não há "Expert 2" no openMSX: os Gradiente Expert são todos MSX1. O Expert Turbo é a opção brasileira compatível.
  - O `AUTOEXEC.BAT` da MSXDOS244 dá "Piping error" quando o boot é pelo Nextor; por isso o Sanyo usa o HD.
- **Como rodar:**
  - Console do openMSX (F10): `source C:/FTP/UFTP/EMU/INICIA.TCL` (Sanyo). Para as outras: `set uftp_maq EXPERT` (ou `NMS`) antes do `source`.
  - Por fora: `EMU\RODAR.CMD` (Sanyo), `RODAR EXPERT` ou `RODAR NMS`.
  - `EMU\UFTP.TCL`: velocidade máxima, digita `<drive>` / `ENV <drive>` / `CD \SRC` / `MAKE` (drive C: no Sanyo, B: nas outras), espera `SRC\UFTP.COM` (até 15 min), volta à velocidade normal, roda `UFTP` e grava uma captura em `Documentos\openMSX\screenshots\uftp*.png`.
- **Compilação no emulador: no HD, em `A:\UFTP`** (decisão do usuário, 16/10/2026), com `EMU\HD.TCL` (`uftp_hd_all` copia e compila; `uftp_hd_export` traz o `UFTP.COM` para `C:\FTP\UFTP`). O disquete virtual de 720 KB (projeto em C:) não comporta mais a compilação. A pasta do PC continua sendo o original.
- **Rede:** o openMSX 21.0 instalado não tem extensão de rede/TCP/IP UNAPI (só RS232Net). No emulador, o UFTP informa que não há pilha TCP/IP. As etapas de rede (4 em diante) vão exigir hardware real ou outra solução.
- COMMAND2.COM 2.44 aceita `IF`, `GOTO` etc. em batch; dá para usar isso nos .BAT se o alvo exigir 2.44 (o COMMAND2 2.20 original não tem).

## Linguagem e ambiente

- MSX-C 1.20 (C K&R, sem protótipos com tipos de parâmetro), rodando sob MSX-DOS 2.
- Tipos da biblioteca: `TINY`/`BOOL`/`STATUS` = char, `NAT` = unsigned, `FD` = int.
- **Limite de 6 caracteres significativos nos símbolos externos** (L80). Nomes globais precisam ser únicos nos 6 primeiros caracteres.
- Novos módulos devem entrar nas linhas `FPC` e `L80` do `MAKE.BAT` e do `LINK.BAT` (e na `FPC` do `CC.BAT`), antes de `MLIB/S`.

## Peças da biblioteca relevantes para a UNAPI

- `calslt(slot, adrs, &regs)` (msxbios): chamada inter-slot com `REGS {f, a, bc, de, hl}`. Serve para implementações TCP/IP em ROM.
- `callxx(adrs, &xreg)` (clib, `bdosfunc.h`): chamada direta com `XREG {af, ix, iy, bc, de, hl}`. **É a única rotina de chamada direta usada no programa** (BDOS em `LOCAL.C`, EXTBIO em `UFTP.C`), desde 15/10/2026.
  - Não usar também `callx()` (msxbios): as duas definem o símbolo `RETREG@` (com tamanhos de pilha diferentes) e o L80 avisa `%Mult. Def. Global RETREG`. Com só `callxx` a ligação fica limpa.
  - O `XREG` estático passa os valores devolvidos na chamada anterior (IX, IY etc.) para a seguinte; zerar o que importa antes de cada chamada.
- **A resolver com rotina em assembly (M80):**
  1. `calslt` não devolve IX (`TCPIP_TCP_STATE` retorna em IX o espaço livre de envio).
  2. Implementações em segmento de RAM mapeada (B ≠ FFh na descoberta) exigem o RAM helper.
- Arquivos locais: funções de handle do MSX-DOS 2 em `bdosfunc.h` (`_FFIRST`/`_FNEXT` com `FIB`, `_OPEN`, `_READ`, `_WRITE`, `_CHDIR`, `_GETCD`).

## Hardware de rede (alvo da etapa 4)

- **MSXpico** (cartucho multifunção de Jeroen Taverne, https://github.com/jeroentaverne/msxpico), com módulo WiFi (informado pelo usuário em 15/10/2026).
- Pelo `ReleaseNotes.txt` (v1.34): "New MSX Pico WIFI ROM with help of Oduvaldo Pavan Junior using memory mapped IO", com "WIFI quick receive". A TCP/IP UNAPI vem **em ROM, dentro do cartucho**, com o firmware UNAPI do Oduvaldo (ducasp, https://github.com/ducasp, `ESP8266-UNAPI-Firmware`, UNAPI 1.1).
- Consequências para o UFTP:
  - **Implementação em ROM:** a descoberta deve devolver B = FFh (sem segmento de RAM). A chamada é entre slots (`CALSLT`), com uma rotina em assembly para passar e receber IX. O suporte a RAM helper fica como segunda opção (driver em RAM de outros adaptadores).
  - Consultar `TCPIP_GET_CAPAB` ao iniciar: número de conexões TCP (o FTP precisa de pelo menos duas: controle e dados) e se há DNS.
  - Usar **só o modo PASV** (o MSX abre a conexão de dados).
  - O firmware espera que o MSX leia rápido ou tenha cerca de 2 KB de buffer de recepção.
- **Resultado do `UNAPITST` no MSX real (15/10/2026):**
  - 1 implementação: slot 89h, segmento FFh (ROM), ponto de entrada 4D23h (página 1). Nome "MSXPICO Wi-Fi UNAPI", API 1.2, implementação 1.3.
  - Capacidades: DNS, TCP ativo, TCP passivo (qualquer origem), UDP. **Não** tem o bit de PUSH explícito nem descarte de dados (TCP discard).
  - Features: sem fio, **conjunto de conexões compartilhado** (4 no total para TCP e UDP), assistido por hardware, fragmentação, **`DNS_Q` e `TCP_OPEN` bloqueantes** (mostrar "Connecting..." antes de chamar), verificação de certificado TLS.
  - Capacidades 2: DHCP (IP e DNS), configuração manual de IP, máscara, gateway e DNS, **TLS em conexões ativas** (FTPS possível no futuro).
  - Datagramas: entrada 1500, saída 2048. Rede aberta, IP por DHCP (192.168.1.198, gateway e DNS 192.168.1.1).
  - DNS de `ftp.funet.fi` imediato; duas conexões TCP simultâneas na porta 21 funcionaram; banner `220-` de várias linhas e `QUIT`/`221` corretos.
- **Cuidados para a camada de rede do UFTP:**
  - O `UFTP.COM` passa de 34 KB e ocupa a página 1. A `CALSLT` troca a página 1 durante a chamada; o código que chama volta só depois, então isso funciona, mas **nenhum buffer passado à UNAPI pode estar na página 1** (4000h–7FFFh). Os buffers de rede (recepção, envio, nome do host, bloco do `TCP_OPEN`) devem ficar acima de 8000h (por exemplo no heap, depois do fim do programa) ou na pilha (página 3).
  - A `calslt()` da MLIB basta: o único retorno em IX (espaço livre de envio no `TCP_STATE`) não é necessário; com `ERR_BUFFER` no envio, chamar `TCPIP_WAIT` e repetir.
  - **MSX-C e `printf`/`sprintf`:** passar `char` direto para `%d` sai errado (o `UNAPITST` mostrou o IP como "193.-10586..."); sempre converter para `int`.

## Interface (estilo Midnight Commander)

- Tela feita direto na VRAM por `UI.C` (não usa MSX-CURSES). Detalhes de layout, cores e teclas em `claude/etapas.md`.
- **Cores:** padrão = janela de arquivos branco (7,7,7) sobre preto (0,0,0); destaque preto sobre laranja (7,5,0) no menu, nas teclas e na barra de seleção. O usuário escolhe entre 7 esquemas de menu e 7 de janela em Options > Schema colors (gravado no `UFTP.CFG`). Só existem dois pares de cores por tela em 80 colunas (normal e blink).
- **Barra de seleção com BLINK:** `VOID Blink(char setrst, int pos1, int pos2)` liga (0xFF) ou desliga (0x00) o atributo de blink do VDP entre duas posições de caractere em SCREEN 0, 80 colunas. Com `wrtvdp(13, 0xF0)` o blink fica fixo, sem piscar, e `wrtvdp(12, cores)` define a cor do destaque.
  - Posições lineares: `linha * 80 + coluna`, de 0 a 1919 (tabela de blink em 0800h, 240 bytes = 24 linhas). Uma chamada cobre no máximo 255 bytes de tabela.
  - `SRC\BLINK.MAC` é a cópia usada no programa, com `SETWRT` trocado por `SETWRT@` (nome exportado pela GLIB do MSX-C 1.20). Depende de `SETWRT@` e `VPEEK@` (dentro de `MLIB.REL`).
  - Ao sair do programa, limpar a tabela: `filvrm(0x800, 240, 0)`.

## Status

- Ver `claude/etapas.md`.
