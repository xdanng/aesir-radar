# Aesir Radar para Windows x64

Acompanhe a agenda de bosses e eventos, receba alertas por voz e consulte estatísticas de farm por personagem.

**[Baixar o executável estável](https://github.com/xdanng/aesir-radar/releases/latest/download/AesirRadar.exe)** · [Notas das versões](https://github.com/xdanng/aesir-radar/releases)

## Aesir Radar 2.12.0 · Histórico por personagem

### Drops 80A / 80B

- Clique no nick de um drop ou em uma sugestão da busca para abrir o histórico na mesma janela. Fechar o painel preserva a busca e a posição da lista.
- Confira a quantidade por item e categoria. Expanda o grupo para ver data, horário, mob e mapa quando disponíveis.
- Busque por nick, item, mob ou mapa, inclusive com termos combinados e sem acentos.
- Celular e Drops ficam integrados à navegação lateral. Celular mostra o estado do envio pelo ntfy.

O histórico usa o recorte disponível ao abrir o painel, com até 50 registros do servidor. Entradas idênticas são contadas uma vez. Reabra o painel para ver os dados mais recentes. Não há consultas extras nem armazenamento adicional em disco.

A atualização automática usa o canal oficial. Para instalar manualmente, baixe apenas AesirRadar.exe. O arquivo Radar.bin é usado pelo atualizador para verificar a assinatura.

## Aesir Radar 2.11.1 · Alertas da agenda e PvP

- A agenda usa o relógio do Windows com precisão de milissegundos. Uma verificação local a cada 15 segundos protege contra falhas do temporizador principal, inclusive na bandeja.
- Ao voltar de uma pausa com o Radar aberto, ele recupera avisos atrasados em até cinco minutos. Para cada ocorrência, prioriza o lembrete mais recente e recalcula o tempo restante. Após o primeiro minuto do evento, descarta o aviso.
- A sincronização e a edição da agenda preservam avisos pendentes. O Radar filtra repetições durante a sessão.
- O histórico PvP passa a ser consultado a cada 4 segundos em condições normais, antes eram 10. O Radar aguarda a resposta da consulta anterior e respeita as pausas pedidas pelo servidor. O aviso depende de quando o site registra a morte.
- O arquivo local `%LOCALAPPDATA%\AesirRadar\Agenda.log` registra disparos e falhas em UTC, sem nomes de personagens ou dados do celular. Ele recomeça ao atingir cerca de 32 KB.

## Versão 2.11.0 · Notificações no celular

O novo menu **Celular** envia avisos para Android e iPhone pelo [ntfy](https://ntfy.sh/). Você escolhe os personagens e os tipos de alerta. Pode silenciar o PvP no PC e continuar recebendo os avisos no celular.

- **Mortes PvP** têm prioridade máxima no ntfy e identificam a vítima. O aviso também mostra o adversário, o mapa e o horário quando disponíveis.
- **Vida zerada** usa o log local do jogo. Esse aviso é geral porque o log não identifica o personagem nem distingue uma morte por mob de uma morte PvP.
- **Meus drops** inclui sheltoms de Celesto em diante e equipamentos 80A e 80B. **Subida de nível** também respeita a seleção de personagens.
- **Itens marcados e drops gerais** usam as estrelas e o monitoramento de **Drops 80A / 80B**. Ative o monitoramento nessa janela para receber os avisos do servidor.
- **Bosses e eventos** seguem os horários e as antecedências que você habilitou na agenda.

### Como conectar

1. Instale o [ntfy](https://ntfy.sh/) no celular e permita as notificações.
2. No Radar, abra **Celular** e clique em **Gerar canal e QR Code**.
3. No Android, leia o QR e abra o link no ntfy. No iPhone ou se o link não abrir, escolha **iPhone / manual**, copie o texto do QR e use **+** no ntfy para se inscrever nesse canal em **ntfy.sh**.
4. Clique em **Enviar teste**. Quando receber a mensagem, escolha os avisos e os personagens e ative o interruptor no topo da janela.

**Privacidade** — Os envios começam desligados em novas configurações. O canal gratuito tem um nome aleatório e é público. Quem souber o nome poderá ler e enviar mensagens. Os avisos passam pelo ntfy.sh e podem incluir nomes de personagens e dados do jogo. Guarde o QR em segredo. Se o compartilhar por engano, use **Trocar canal** e faça uma nova inscrição. **Desvincular** interrompe os próximos envios para o canal sem apagar as mensagens já enviadas.

Mantenha o Radar aberto e conectado à internet, inclusive na bandeja. As notificações reaproveitam os dados da agenda e do Farm. O celular não precisa estar na mesma rede do PC.

## Bandeja e histórico pessoal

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

O gerador de QR Code [Nayuki 1.8.0](https://github.com/nayuki/QR-Code-generator/tree/v1.8.0/c) usa a licença MIT. Pressione F1 na janela Celular para consultá-la. cJSON inclui a licença MIT nos arquivos originais. A fonte Grenze Gotisch usa a SIL Open Font License em OFL.txt. As dependências baixadas pelo script de compilação completa têm licenças próprias. O pacote não inclui marcas gráficas ou gravações do servidor.
