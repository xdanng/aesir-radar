# Aesir Radar para Windows x64

Acompanhe a agenda de bosses e eventos, receba alertas por voz e consulte estatísticas de farm por personagem.

**[Baixar o executável estável](https://github.com/xdanng/aesir-radar/releases/latest/download/AesirRadar.exe)** · [Notas das versões](https://github.com/xdanng/aesir-radar/releases)

## Novidades da versão 2.10.0

Em **Configurações**, desligue **Minimizar para a bandeja** para manter o Radar na barra de tarefas ao minimizar ou pressionar Esc. Clique em **Salvar**. A opção vem ligada e independe de **Iniciar com o Windows**.

O histórico de **Meu farm** exibe apenas os sheltoms de Celesto em diante e os equipamentos 80A e 80B do personagem selecionado. A sessão conserva os totais completos. A janela de drops do servidor tem filtros independentes.

## Avisos de morte

Em **Meu farm**, use **PvP** para controlar a voz e o aviso de mortes confirmadas pelo servidor. **Mobs / log** controla o aviso visual de vida zerada. O log também pode registrar PvP, pois não identifica a causa. **Silenciar mortes** desativa os dois avisos sem interromper a contagem da sessão, os drops ou os alertas de eventos. A escolha vale para todos os personagens e fica salva no PC.

## Drops 80A e 80B

Abra **Drops 80A / 80B**, ative o monitoramento e marque estrelas em **Itens com áudio** ou no histórico. A lista de marcados fica salva neste PC. **Testar aviso** usa o último item marcado. Selecione Voz HD nas configurações para ouvir nome e categoria. A geração de voz usa um serviço online e reaproveita os áudios em disco.

O catálogo local começa com 33 itens e registra os equipamentos observados nas consultas normais, mesmo sem estrela. Cada item é identificado por nome e categoria. A recuperação de avisos após reiniciar considera até 50 registros das últimas 24 horas após a primeira leitura. A agenda e o monitoramento continuam funcionando com a janela de drops fechada e o Radar ativo na bandeja.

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

