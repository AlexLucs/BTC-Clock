# BTC Clock

O **BTC Clock** é um relógio que funciona como painel de criptomoedas: mostra a cotação do BTC em reais ou de outros pares da Binance (até 3 ao mesmo tempo, como ETH/BRL ou BTC/USDT), a variação em 24 h ou no dia e até 3 gráficos de velas, tudo em rodízio. Funciona sozinho, sem computador ligado, e se atualiza pelo GitHub.

<img width="300" height="201" alt="Relógio_pequeno+" src="https://github.com/user-attachments/assets/5711cb88-e260-4f6d-b05a-495eaf86c36c" /><img width="300" height="201" alt="Relógio_pequeno-" src="https://github.com/user-attachments/assets/c80bc483-ab92-4f1e-ac84-c38ba0514fa9" />


Existe em duas variantes, com as mesmas funções e a mesma configuração:

| | **Estável** (recomendada) | **Desenvolvimento** |
|---|---|---|
| Para quem | uso normal | quem testa versões novas antes de liberadas |
| Recebe | a versão marcada como *latest* no GitHub | a versão mais nova publicada, antes de liberada |
| Diagnóstico na página | não (menos memória e firmware menor) | sim (memória, conexões, desempenho, log detalhado) |
| Arquivo | `BTC_Clock_x.y.z.bin` | `BTC_Clock_x.y.z_dev.bin` |
| Versão mostrada | `0.8.0` | `0.8.0 dev` |

---

## Requisitos

- **Relógio BTC Clock** com o firmware instalado.
- **Wi-Fi 2,4 GHz** com acesso à internet. Pode ser a rede principal ou a de convidados. Muitos roteadores isolam os aparelhos da rede de convidados, o que impede o acesso à página do relógio. Nesse caso, desligue o isolamento (opção com nomes como *isolamento de clientes* ou *AP isolation*) ou use a **rede principal**.
- **Computador ou celular** com navegador, conectado à **mesma rede** do relógio, para a configuração.
- **Nunca coloque o relógio na DMZ nem o exponha diretamente à internet.** A página tem senha, mas é HTTP simples e foi feita só para a rede local.
- Recomendado: reservar um IP fixo para o relógio no roteador (reserva de DHCP pelo MAC, que aparece na lista de aparelhos do roteador e, na variante Desenvolvimento, no Diagnóstico da página). O relógio também atende por `http://btc-clock.local`; se esse endereço não funcionar na sua rede, acesse pelo IP.

## Primeiro uso

1. **Ligue o relógio na tomada.** Aparece o "B" com *Conectando a…* e a versão no canto.
2. **Wi-Fi:** o relógio tenta as redes que já estão configuradas nele.
   - Se nenhuma conectar, ele cria a rede **`BTC-Clock`**. A tela mostra o nome da rede, a senha e o endereço `http://192.168.4.1`. Conecte o celular ou o computador a essa rede, abra o endereço e entre com o usuário `admin` e a senha da tela. Na seção **Wi-Fi** da página, escolha a rede da sua casa. O relógio testa por até 25 s e só salva se conectar; depois a rede `BTC-Clock` some sozinha.
3. **Senha:** cada aparelho tem a **própria senha aleatória** (formato `xxxx-xxxx-xxxx`). Enquanto ninguém entrou com ela, aparece na **tela de acesso**:
   ```
   Acesse 192.168.x.x
   Usuário: admin
   Senha:
   abcd-efgh-jkmn
   ```
4. **Abra a página** `http://btc-clock.local` (ou `http://<IP do relógio>`) e entre com **`admin`** (minúsculo) e a senha. O navegador pode guardá-la.
5. Ajuste o que quiser (veja abaixo) e toque em **Salvar configuração**.

Quando o Wi-Fi conecta, a tela mostra *Buscando a cotação…* e, em poucos segundos, a primeira tela com dados.

### Esqueci a senha

Nenhuma das formas exige abrir o aparelho:

- **Pela tomada:** ligue o relógio, espere o "B" aparecer, **tire da tomada antes de 10 s** e ligue de novo. A senha fica 1 min na tela.
- **Sem Wi-Fi:** com o roteador desligado (ou fora de alcance) por 3 min, a tela da rede `BTC-Clock` mostra a senha atual.

## Usando a página de configuração

**Regra geral:** cada ajuste vale **na hora**, sem botão de aplicar. Para que continue valendo depois de reiniciar ou de faltar energia, toque em **Salvar configuração** na barra do topo, que mostra se há mudanças não salvas. Nos campos de número, o relógio recebe o valor 1 s depois do último clique ou tecla; enquanto você ajusta, a página não troca o que está no campo.

### Barra do topo
- **Salvar configuração:** grava tudo o que foi mudado.
- **Restaurar padrão:** volta tudo ao padrão de fábrica, esquece a rede configurada e **gera uma senha nova** (mostrada na página e na tela). Use só se quiser recomeçar do zero.
- **Aviso de versão nova:** aparece aqui, com o botão **Instalar agora** (veja *Atualizações*).

<img width="811" height="669" alt="image" src="https://github.com/user-attachments/assets/4b834b1a-296a-4008-b8b0-c1a3ad3e9573" />

### Telas e rodízio
O relógio alterna entre as telas escolhidas. Somando a Principal e os gráficos, dá para usar **até 3 pares diferentes** da Binance; a página mostra quantos estão em uso.
- **Principal:** preço e variação de **até 3 pares**, um de cada vez. Toque em **+ Par** para acrescentar (BTC/BRL, BTC/USDT, ETH/BRL, XRP/BRL ou **Outro…**, que aceita qualquer par à vista da Binance, como `SOLBRL`) e no **×** para tirar. Escolha a variação de **24 h** ou **No dia (desde 00:00)**; no segundo caso, o painel mostra "VARIAÇÃO dd/mm". Defina por quantos segundos cada par fica na tela, ou desmarque *mostrar* para tirar a Principal do rodízio.
- **Gráficos:** **até 3**, cada um com o seu **período** (1 h, 2 h, 4 h, 6 h, 12 h, 1 dia, 3 dias, 1 semana) e o seu **par**; por exemplo, 1 dia do BTC, do ETH e do XRP. Use **+ Gráfico** para acrescentar e **×** para tirar. Não é possível repetir o mesmo período com o mesmo par. Os gráficos aparecem do menor para o maior período, todos com a mesma duração; no topo, o preço e a variação do período, e o par aparece junto do período (exceto o BTC/BRL).
- **Ordem:** *Principal, depois os gráficos* (todos os pares da Principal e depois os gráficos) ou *Cada par com os gráficos dele* (BTC → gráfico do BTC → ETH → gráfico do ETH…).
- **Sequência:** prévia de como fica o rodízio.

Um par escolhido em **Outro…** é conferido na Binance pelo navegador antes de ser aceito. Pares cotados em dólar aparecem com **US$**; preços abaixo de 10.000 aparecem com pelo menos 2 casas decimais (ex.: 3.123,44 ou 12,346).

Se a Binance ficar mais de 2 min sem responder, o painel fica âmbar e os números em cinza até a cotação voltar.

### Tela
- **Brilho:** pelo controle deslizante ou digitando o número (1 a 100).

### Wi-Fi
- **Procurar redes**, escolher a rede e digitar a senha. O relógio testa antes de salvar; se não conectar, continua na rede anterior. A página mostra a data da última troca.
- **Esquecer:** apaga a rede configurada pela página.

### Senha
- **Gerar senha aleatória:** cria uma nova e mostra numa janela com **Copiar** e **Continuar com a senha nova** (entra sem pedir login de novo).
- Ou escolha a sua: 8 a 32 caracteres, sem espaço, que caibam na tela.
- A mesma senha vale para a página, para a rede `BTC-Clock` e para gravar firmware.

### Servidores (Binance e DNS)
Normalmente não é preciso mexer. Dá para escolher o servidor preferido da cotação e do histórico dos gráficos; se ele falhar, o relógio usa outro e volta a tentar o preferido a cada 30 min (o botão **Voltar ao escolhido agora** força a volta). O **DNS principal** é escolhido numa lista: Quad9 (padrão), Cloudflare, Google, OpenDNS, AdGuard, NextDNS, **DHCP da rede** (o DNS que o roteador informa) ou **Outro…** (digitando o IP). Ele só é trocado se responder a um teste; se falhar depois, entra o DNS do DHCP da rede.

### Processador
- **80 ou 160 MHz.** 160 MHz deixa o desenho um pouco mais rápido, mas esquenta mais e limita o brilho a 50%. 80 MHz é suficiente.

### Proteção de tela
- Uma passada rápida por todas as cores na tela inteira (~10 s), para evitar marcas na tela. Ligue, escolha o intervalo em minutos e use **Testar agora** para ver.

### Log e Status
- **Log:** os últimos acontecimentos. Na Estável, só os eventos (partida, rede, senha, configuração salva, atualizações, gravação de firmware); no Desenvolvimento, também conexões, histórico e servidores.
- **Status:** resumo do que está na tela, da cotação de cada par em uso e do estado da conexão.
- **Diagnóstico** (só no Desenvolvimento), recolhível: memória, conexões, rede, sinal do Wi-Fi e desempenho. **Zerar estatísticas** recomeça as medições.

### Sistema
- **Atualizar firmware:** gravação manual de um arquivo `.bin` (veja abaixo).
- **Reiniciar:** reinicia o relógio (o que não foi salvo se perde).

## Atualizações

O relógio procura versões novas no GitHub sozinho. **Todo firmware baixado é conferido por assinatura digital**; um arquivo adulterado ou corrompido é recusado e o firmware atual continua.

Na seção **Atualizações (GitHub)**:
- **Verificar atualizações (uma vez por semana):** ligada por padrão. A verificação acontece durante a proteção de tela, com a faixa *Procurando atualizações* piscando. **Verificar agora** faz na hora. A data da última verificação e a versão encontrada ficam guardadas: depois de faltar energia, o relógio continua contando a semana e mantém o aviso de versão nova.
- **Instalar agora** (no aviso do topo): o relógio reinicia, baixa e confere a versão nova mostrando o andamento na tela e reinicia nela em alguns minutos. A configuração e a senha são mantidas.
- **Atualização automática:** desligada por padrão. Ligada, instala sozinho a versão nova entre **02:00 e 05:00**, com no máximo uma tentativa por dia.
- **Variante:** mostra se o relógio está na **Estável** ou no **Desenvolvimento**. A variante decide de onde vêm as versões novas: a Estável recebe a versão *latest*; o Desenvolvimento, a mais nova publicada. Cada uma só instala a própria variante.
- Depois de mudar essas opções, **salve a configuração**.

### Trocar de variante

A configuração salva, a senha e o Wi-Fi valem nas duas variantes: trocar não perde nada.

- **Do Desenvolvimento para a Estável:** em **Atualizações → Variante**, toque em **Passar à Estável**. O relógio instala a versão *latest*, pelo mesmo caminho seguro das atualizações. Se a *latest* for mais velha que a instalada, nada muda e a página avisa.
- **Da Estável para o Desenvolvimento:** é manual. Baixe o `BTC_Clock_x.y.z_dev.bin` de uma [release](https://github.com/AlexLucs/BTC-Clock/releases) e grave em **Sistema → Atualizar firmware** (veja *Atualização manual*).

Se algo falhar (internet, assinatura, espaço), nada é gravado e o relógio volta ao firmware que já estava. A única etapa sensível é a cópia final, de poucos segundos: **não tire o relógio da tomada enquanto a tela de instalação estiver ativa.** O resultado da última instalação aparece no log e na página.

### Atualização manual

Em **Sistema → Atualizar firmware** (`http://<IP>/update`), escolha o `.bin` de uma [release](https://github.com/AlexLucs/BTC-Clock/releases) e confirme: `BTC_Clock_x.y.z.bin` para a Estável ou `BTC_Clock_x.y.z_dev.bin` para o Desenvolvimento. A página informa o maior arquivo aceito e recusa arquivos inválidos ou a mesma versão e variante já instalada. Não desligue o relógio durante a gravação.

## Se algo der errado

- **Modo seguro:** se o firmware travar 3 vezes seguidas logo na partida, o relógio abre uma página mínima com *Atualizar firmware*, log e reiniciar, para gravar outra versão.
- **Atualizador (`SDP_Atualizador`):** firmware mínimo que só serve para gravar outro firmware. Use sempre a versão mais recente.
- **Adaptador USB-TTL (3,3 V):** último recurso, se nada responder. A porta USB do relógio só fornece energia; é preciso abrir o aparelho e ligar o adaptador nos pads TX, RX, GND e 3,3 V, com o GPIO0 no GND ao energizar.

## Licença

© 2026 AlexLucs. Uso, modificação e redistribuição **livres para fins não comerciais**, com citação da autoria, pela [PolyForm Noncommercial 1.0.0](LICENSE.md).

- **Pode:** usar, estudar, modificar e compartilhar, com ou sem mudanças, sem finalidade comercial.
- **Precisa:** ao compartilhar, incluir a licença (ou o endereço dela) e a linha `Required Notice: Copyright 2026 AlexLucs (https://github.com/AlexLucs/BTC-Clock)`.
- **Não pode:** usar ou vender comercialmente o projeto ou uma adaptação dele. Para isso, peça autorização ao autor.

Este resumo não substitui o texto da licença. Os componentes de terceiros têm licenças próprias: veja [TERCEIROS.md](TERCEIROS.md).
