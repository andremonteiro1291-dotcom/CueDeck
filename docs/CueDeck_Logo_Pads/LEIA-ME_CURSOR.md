# CueDeck — logo escolhido: Pads

Usar os assets fornecidos; não redesenhar ou substituir o símbolo.

- `PNG/CueDeck_Logo_Transparente.png`: logo completo com letras escuras; aplicar em fundo claro.
- `PNG/CueDeck_Simbolo_512.png`: símbolo isolado com transparência; adequado ao cabeçalho escuro da aplicação.
- `ICO/CueDeck.ico`: recurso Windows, com tamanhos 16, 24, 32, 48, 64, 128 e 256 px.
- `JPEG/`: imagens sem transparência, já compostas sobre o fundo indicado no nome.
- `WEBP/`: versões lossless com transparência.

Na UI escura usar o símbolo PNG e renderizar o nome CueDeck como texto nativo claro (ex.: Segoe UI Semibold, #EEF2F6). Assim o nome mantém contraste e escala com o DPI. Não aplicar um fundo preto ao PNG transparente. Para o logo completo raster, usar uma superfície clara.

Preservar proporções, nunca esticar. Utilizar o ICO no recurso do executável e o símbolo nas tarefas/notificações. Exemplo de recurso Windows: `IDI_APP_ICON ICON "assets/branding/CueDeck.ico"` (adaptar caminhos ao projeto).

O ficheiro ICO contém o símbolo sem lettering, para legibilidade em tamanho pequeno. Os PNG pequenos foram reduzidos a partir do símbolo original. As imagens são raster; não há SVG vetorial neste pacote. O JPEG não suporta transparência.

Estes ficheiros correspondem à primeira proposta escolhida: grelha de quatro pads com play no pad superior direito. As experiências posteriores com letras brancas não integram o pacote final.
