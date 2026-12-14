# Aesir Radar para Windows x64

Acompanhe a agenda de bosses e eventos, receba alertas por voz e consulte estatísticas de farm por personagem.

**[Baixar o executável estável](https://github.com/xdanng/aesir-radar/releases/latest/download/AesirRadar.exe)** · [Notas das versões](https://github.com/xdanng/aesir-radar/releases)

## Código-fonte da versão 2.7.2

O botão **Verificar atualizações** fica no rodapé do menu lateral e mostra a versão instalada. O código desta página pode estar à frente da versão estável.

## Licença e autoria

Copyright © 2026 xdanng. O código original do Radar está sob a [licença MIT](LICENSE). Você pode usar, modificar e distribuir o código, inclusive comercialmente. Preserve os avisos de direitos autorais e de permissão nas cópias ou porções substanciais do software. Componentes de terceiros seguem suas próprias licenças.

## Teste local

Instale o Zig 0.13.0 no PATH. Abra o PowerShell 7 nesta pasta e execute `./local.ps1`. O script compila RadarLocal.exe sem depender de Python, da chave de publicação ou dos arquivos de arte e áudio do servidor. A variante local usa ícones alternativos, omite os banners e as gravações e desativa o atualizador do canal de distribuição. Use um perfil Windows separado para testes interativos, pois o aplicativo compartilha os dados do Radar em %LOCALAPPDATA%\AesirRadar.

## Integração

- radar.cpp reúne a janela e a agenda. menu.h desenha a barra lateral. version.h define a versão exibida e o número usado pelo atualizador.
- sync.h e farm.h consultam o site. roster.h gerencia os personagens. watch.h acompanha registros locais. Confirme os limites de consulta com o administrador antes de ampliar a distribuição.
- Para a interface completa, forneça os BMP, ICO e WAV autorizados nos caminhos indicados em ui.rc. Com uv, Python 3.13 e Zig instalados, execute `./compilar.ps1`. O script gera o auxiliar de voz a partir de gerar.py e o inclui no executável. A síntese online envia o texto a um serviço externo.
- Antes de distribuir uma variante independente, defina outro canal em update.h e substitua public.h e recovery.h pelas chaves públicas do novo mantenedor. Guarde as chaves privadas fora do repositório. A compilação completa mantém o canal original por padrão e pode ser substituída pelas atualizações de xdanng.
- Para testar a interface sem abrir a sessão normal, use os argumentos /verify e /verifyfarm em uma pasta temporária com LOCALAPPDATA isolado. Cada teste grava preview.bmp e retorna zero em caso de sucesso.

## Componentes

cJSON inclui a licença MIT nos arquivos originais. A fonte Grenze Gotisch usa a SIL Open Font License em OFL.txt. As dependências baixadas pelo script de compilação completa têm licenças próprias. O pacote não inclui marcas gráficas ou gravações do servidor.

