# Etapa 8: plano de overlays (rascunho, 17/10/2026)

## Situação medida (v1.3)

- Código 0100–B990, dados B991–C790, `@ENDX@` = C791. Livre: 2.816 bytes; a conexão reserva 1.296 (`BUFT`).
- O programa já ocupa as páginas 0, 1, 2 e entra na 3. O `MAPPER.MAC` usa a página 2 para copiar segmentos, e por isso ele e o `MPBUF` ficam na página 0.

## Consequência para o desenho

- **Segmento da mapper NÃO serve como lugar de execução do overlay.** A página 2 é onde o código principal roda; trocar o segmento dela derrubaria o próprio programa. A mapper só serve como *depósito* (cópia por LDIR para a região de overlay).
- Então: uma **região de overlay fixa** (buffer reservado no fim do programa, tamanho = maior overlay) e o código é trazido para lá.
- Ganho líquido = soma dos módulos movidos − tamanho da região. Só vale mover módulos grandes e que não rodam juntos.

## Candidatos (tamanho aproximado dos .REL)

| Módulo | .REL | Uso | Observação |
|---|---|---|---|
| OPS (Delete/Mkdir/Rename/Move) | ~6 KB (estimar) | pontual | Bom candidato; já foi dividido em `dloc`/`drem`/`opdel` |
| MENU: Help (`MNHELP`) | parte de 7.932 | pontual | Separar Help num módulo próprio |
| CONN + CFG (Connect/Favorites) | 3.605 + 3.113 | só ao abrir | CFG também lê/grava o .CFG na partida: fica residente a parte de carga |
| SPLASH | 1.305 | só na partida | Pequeno, mas grátis |
| XFER | 4.703 | transferências | Usa muito; provavelmente residente |
| PANEL, FTP, FTPLS, NET, UI, LOCAL | — | sempre | Residentes |

Região de overlay sugerida: ~6 KB (tamanho do maior). Meta: liberar uns 8–10 KB para View e Edit.

## Medição exata (17/10/2026, DRLINK no openMSX)

Cada módulo foi ligado sozinho com `DRLINK Z[L]=MODULO`; o LINK imprime `CODE SIZE` e `DATA SIZE`. Os `.REL` do HD são de hoje (os do PC em `SRC` estão velhos).

| Módulo | Código | Dados | Uso |
|---|---|---|---|
| UFTP | 0.4K | 4 | sempre |
| UI | 2.4K | 165 | sempre |
| SPLASH | 1.0K | 0 | só na partida |
| PANEL | 6.7K | 308 | sempre |
| LOCAL | 2.4K | 279 | sempre |
| MENU (menus, Help, diálogos DL*) | 6.5K | 90 | quase sempre; Help separável |
| CONN | 3.3K | 223 | só ao conectar |
| XFER | 4.4K | 338 | transferências |
| **OPS** | **3.4K** | 416 | pontual |
| CFG | 2.5K | 1.4K | partida + favoritos |
| NET | 2.2K | 91 | sempre |
| FTP | 5.8K | 95 | sempre |
| FTPLS | 2.8K | 186 | sempre |
| BLINK/FONT/MYPRT/MAPPER/MAINU | 0.1+0.3+0.6+0.5+0.01K | 0 | sempre |

**Conclusão:** OPS tem 3,4 KB (não 6). Movendo OPS + CONN + SPLASH + Help de MENU (~1,5 KB?) = ~9 KB, com região de ~3,5–4 KB, o ganho líquido é de **~5 KB**, além dos 2,8 KB livres de hoje. Mais overlays só para View/Edit, que já nascem assim.

## DRLINK: opções confirmadas no MSX (v1.31)

- `ENV A:\UFTP` precisa ter sido dado, senão `DRLINK` dá "Unrecognized command". Local do DRLINK.COM: `C:\FTP\MSX_C1.20\BIN` e `C:\FTP\UFTP\BIN` (idênticos, 15.744 bytes).
- **Imprime sozinho o mapa**: endereço de cada símbolo público, `ABSOLUTE`, `CODE SIZE (ini-fim)`, `DATA SIZE`, `COMMON SIZE` e `USE FACTOR`. E grava `NOME.SYM` ao lado (lista de símbolos). Para salvar o mapa: `DRLINK ... > MAPA.TXT` (não testado).
- `[Pnnnn]` origem do código (hexa). `[L]` origem 0000. `[M]` origem 0100. `[A]` usa arquivos temporários (já usado no `LINK.BAT`). `[Dnnnn]` aceito, mas sem dados no teste não deu para ver o efeito. `[N]` é inválido (`?`). Nenhuma opção de overlay apareceu.
- **O arquivo de saída é imagem a partir de 0100**: `T[A,P8000]=MAPPER` gera `T8.COM` de **33.152 bytes** (do 0100 ao 820E, preenchido). Sem `[A]`, com `[P8000]`, o `.COM` sai com 0 bytes. Então, para um overlay em endereço alto, o arquivo traz `origem − 0100` bytes de enchimento: o carregador do overlay faz `_SEEK` por cima dele (ou o próprio MAKE corta o arquivo). Escolher a região de overlay o mais baixo possível reduz o enchimento.
- Os endereços do `.SYM`/mapa de um link servem para montar a tabela de saltos do overlay (saltos residentes em endereços fixos).
## Mecanismo proposto

1. **Resolução de símbolos sem depender do ligador.** O overlay é ligado como programa separado com origem fixa (a região). As funções residentes que ele chama são resolvidas por uma **tabela de saltos residente** em endereço fixo (em `MAINU.MAC` ou módulo novo), e o overlay chama `jp TABELA+n`. Isso evita que o DRLINK precise importar o `.SYM` do principal.
2. **Chamada.** Stub residente `ovcall(num, ...)`: se o overlay `num` já está na região, salta; senão carrega e salta. Parâmetros do MSX-C (HL, DE, BC) passam intactos.
3. **Origem do código:** arquivo `UFTP.OV1`... ao lado do `UFTP.COM` (como o `UFTP.CFG`), lido com `_OPEN`/`_READ`. Opção 2: no início o stub copia os overlays para segmentos da mapper (ALL_SEG) e depois carrega por LDIR (rápido, sem disco). A mapper já é exigida.
4. **Dados:** variáveis globais ficam no principal. Overlay só tem código e constantes; `static` dentro do overlay só se for temporário.
5. **Erro de arquivo faltando:** mensagem "Overlay file missing" e volta ao painel.

## Perguntas em aberto (verificar antes de codificar)

- O DRLINK 1.31 tem texto "OVL"/"?OVLAY?" no binário, então deve gerar overlays. Falta achar a sintaxe (não há manual na pasta). Testar no MSX: `DRLINK OVLTEST[...]=...` e ver o que sai. Se não servir, usar o plano do item 1 com `[Pxxxx]` e origem manual.
- O gerador de código do MSX-C usa chamadas à CRUN (`@MUL`, `@DIV` etc.); o overlay também precisa delas: ligar CRUN no overlay (duplica ~1,6 KB) ou chamar a do principal via tabela.
- Quanto de memória os overlays liberam *de fato*: medir os tamanhos reais em `UFTP.SYM` por módulo.
- Relocação da pilha/`@ENDX@`: a região de overlay entra antes de `@ENDX@` e mexe no heap (`ALLOC@`, `BUFT`).

## Ordem sugerida

1. Medir tamanho de cada módulo a partir do mapa de ligação (gerar `UFTP.MAP`).
2. Protótipo mínimo: SPLASH como overlay (menor risco), com tabela de saltos e stub.
3. Passar OPS, depois Help e CONN/CFG.
4. View e Edit já nascem como overlays.
