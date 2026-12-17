# Honeypot educativo com portal — NodeMCU ESP8266 + MikroTik

Projeto de aula para demonstrar DNS, HTTP, cabeçalhos e registro de eventos em uma rede local controlada. O MikroTik cria a rede isolada e faz o roteamento; o NodeMCU entra nessa rede e hospeda o portal e o painel. Captura e análise de arquivos PCAP não fazem parte desta aplicação e exigem configuração separada.

## Limites de privacidade do projeto

- O portal informa o propósito da atividade e pede participação antes de registrar eventos.
- O HotSpot usa o identificador Wi-Fi do aparelho internamente para limitar a sessão de teste; o ESP não recebe nem guarda esse identificador.
- Não há formulário de login. O botão de simulação cria um evento fictício sem enviar senha.
- O firmware não registra campos de autenticação, nomes, e-mails ou MAC addresses. Rotas automáticas/desconhecidas, como verificações de conectividade e `/chat`, são respondidas pelo portal, mas não aparecem no painel.
- Após o consentimento, os eventos do exercício podem conter IP local, caminho HTTP, User-Agent, idioma, Host e Referer.
- O corpo HTTP só é registrado em `/lab/request`, que aceita exclusivamente um JSON fictício fixo enviado pelo botão do portal. Não envie conteúdo próprio, credenciais ou dados pessoais.
- O registro é mantido somente na RAM: cabem 20 eventos, os mais antigos são sobrescritos e todos são apagados ao reiniciar o ESP ou limpar o painel.
- Use um SSID próprio da aula, isolado das redes reais do laboratório. Se essa rede tiver acesso à internet, capture somente o tráfego dos seus dispositivos de teste e avise os participantes.

## Hardware e IDE

- NodeMCU baseado no ESP8266, como **NodeMCU 1.0 (ESP-12E Module)**.
- Cabo USB de dados.
- Arduino IDE com o pacote de placas ESP8266 instalado.
- As bibliotecas `ESP8266WiFi`, `ESP8266WebServer` e `DNSServer` acompanham o core ESP8266.

Não é necessário microfone nem módulo adicional. No modo MikroTik, a placa opera como cliente Wi-Fi de 2,4 GHz e servidor HTTP local. O modo AP independente continua disponível para testar o portal sem roteador.

## Configuração antes da aula

Abra `honeypot_cativo_nodemcu.ino` e configure no início do arquivo o nome e a senha da rede isolada criada no MikroTik, além da senha do painel:

```cpp
constexpr char LAB_WIFI_SSID[] = "AULA-HONEYPOT-EDU";
constexpr char LAB_WIFI_PASSWORD[] = "CONFIGURE_SENHA_DO_LAB";
constexpr char ADMIN_USER[] = "professor";
constexpr char ADMIN_PASSWORD[] = "TROQUE-A-SENHA-DO-PAINEL";
```

O sketch inicia no modo `MikroTikStation`. As credenciais Wi-Fi não são impressas no Monitor Serial. Para testar sem o MikroTik, mude `NETWORK_MODE` para `NetworkMode::StandaloneAp` e configure também `AP_PASSWORD`.

## Integrar o portal ao MikroTik HotSpot

O arquivo [`mikrotik/login.html`](mikrotik/login.html) é a página de entrada do HotSpot. Ela mostra o portal servido pelo ESP em um quadro, aguarda a confirmação do botão de consentimento e então envia ao MikroTik a autenticação `trial` do próprio aparelho. O identificador usado pelo MikroTik não é incluído na URL do ESP.

O perfil de teste está configurado para até 30 minutos de acesso por aparelho, com nova tentativa após um dia. O HotSpot identifica os aparelhos localmente para aplicar esse limite. O ESP guarda apenas o IP local e os metadados descritos no aviso.

Antes de começar, confirme no Monitor Serial o IP atual do ESP. O exemplo dos arquivos usa `192.168.88.253`; se o IP for outro, atualize-o em `mikrotik/login.html`, nas instruções e na regra de Walled Garden. Reserve esse IP no DHCP do MikroTik para ele não mudar.

As instruções incluem backup, configuração do perfil, Walled Garden, instalação da página e reversão: [`mikrotik/INSTRUCOES.md`](mikrotik/INSTRUCOES.md).

## Gravar e usar

1. Configure uma rede Wi-Fi de laboratório no MikroTik e conecte a ela somente os dispositivos de teste. Não altere o roteador da operadora para esta atividade.
2. Abra a pasta `honeypot_cativo_nodemcu` na Arduino IDE, selecione **NodeMCU 1.0 (ESP-12E Module)** e a porta USB correspondente.
3. Grave o sketch e abra o Monitor Serial em `115200` baud. Depois de conectar ao MikroTik, o ESP imprime o endereço IP recebido por DHCP.
4. Com o HotSpot integrado, conecte o celular à rede. Se a tela de entrada não abrir automaticamente, acesse `http://192.168.88.1/login`. O portal do ESP aparece dentro da página de entrada do MikroTik.
5. O participante lê o aviso e clica em **Li o aviso e aceito participar**. O ESP registra o aceite e o MikroTik libera a sessão `trial`. Depois, abra `http://IP_DO_ESP/` para usar os botões da simulação. **Simular tentativa de acesso** cria um evento sem corpo; **Enviar exemplo de requisição HTTP** envia o JSON fixo.
6. No navegador do professor, abra `http://IP_DO_ESP/admin` e use as credenciais do painel configuradas no sketch.
7. Para apagar os eventos antes do fim da aula, use **Apagar registros**; reiniciar a placa também limpa a RAM.
8. A aplicação não faz captura de pacotes da rede. O painel mostra somente os eventos HTTP que o próprio ESP recebe nos endpoints do exercício.

## Limitações

- A lista de consentimentos do painel guarda até oito endereços locais. O limite de clientes Wi-Fi configurado no ESP vale apenas no modo AP independente; no modo MikroTik, a capacidade depende do roteador.
- O servidor HTTP embarcado atende uma conexão de cada vez; em uma aula, faça os grupos acessarem o portal em sequência.
- Os tempos no painel são segundos desde a inicialização, não horário civil: o projeto offline não consulta NTP.
- O painel fica no próprio NodeMCU e é acessível aos dispositivos conectados à mesma rede de laboratório, mas exige autenticação HTTP. Como a página usa HTTP sem TLS, a senha do painel é apenas uma separação básica para a demonstração; não reutilize uma senha pessoal.
- MQTT foi deixado fora desta primeira versão, que não depende de um broker.
- No modo AP independente, o DNS responde com o IP do ESP para os nomes consultados pelos clientes daquele AP. No modo MikroTik, o HotSpot do roteador controla o acesso e encaminha a página de entrada ao portal do ESP.
- A liberação de acesso é um período de teste do MikroTik, limitado por aparelho. O HotSpot ainda mostrará o status do roteador depois da autenticação; o ESP continua disponível pelo endereço reservado.
- Sem um enlace de internet na porta WAN do MikroTik, o portal local e o registro no ESP funcionam, mas não há acesso à internet. O HotSpot controla HTTP; ele não descriptografa HTTPS.
- O RouterOS instalado é 7.8. Faça backup antes de alterar a configuração e não exponha o painel do roteador à internet.

## Roteiro curto de discussão

1. Compare os cabeçalhos enviados em dois navegadores diferentes.
2. Observe que o User-Agent identifica características do navegador, mas não prova a identidade da pessoa.
3. Compare uma requisição à página com o evento de tentativa simulada.
4. Veja no painel o corpo JSON fixo enviado a `/lab/request` e compare-o com o método e os cabeçalhos HTTP.
5. Discuta por que coletar uma senha real seria desnecessário para ensinar os mesmos conceitos.
6. Limpe os eventos e reinicie a placa ao final da atividade.
