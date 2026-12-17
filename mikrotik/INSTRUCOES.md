# Integrar ESP8266 ao MikroTik HotSpot (RouterOS 7.8)

O MikroTik atende a página de entrada do HotSpot. Ela incorpora o aviso hospedado no ESP; quando o participante aceita, o ESP registra o evento e avisa a página do roteador, que autentica o aparelho com o acesso temporário `trial`.

O MAC é usado somente pelo HotSpot para controlar uma sessão de até 30 minutos por dia. A página não o envia ao ESP. Não há captura de conteúdo HTTPS.

## Antes de instalar

1. Deixe o ESP conectado ao Wi-Fi do MikroTik e confira no Monitor Serial o IP atual. O `login.html` incluído usa `192.168.88.253`. Se o endereço for diferente, substitua-o no `src` do `iframe` e em `portalOrigin` no arquivo.
2. No MikroTik, confirme a concessão DHCP do ESP:

   ```routeros
   /ip dhcp-server lease print where address=192.168.88.253
   ```

   Se aparecer como dinâmica, torne-a estática para o endereço não mudar:

   ```routeros
   /ip dhcp-server lease make-static [find where address=192.168.88.253]
   ```

3. Salve um backup do MikroTik antes de alterar a página:

   ```routeros
   /system backup save name=antes-portal-esp
   ```

4. Confira o nome do perfil HotSpot:

   ```routeros
   /ip hotspot print
   /ip hotspot profile print
   ```

   O assistente usado neste projeto normalmente cria `hotspot1` e `hsprof1`. Se o perfil tiver outro nome, troque `hsprof1` nos comandos abaixo.

## Configurar o HotSpot

No terminal do MikroTik, execute:

```routeros
/ip hotspot profile set [find name=hsprof1] login-by=http-chap,trial trial-uptime=30m/1d
/ip hotspot walled-garden ip add action=accept dst-address=192.168.88.253 protocol=tcp dst-port=80 comment="Portal de consentimento ESP"
```

A primeira linha permite o acesso de teste por até 30 minutos, com nova tentativa depois de um dia. A segunda deixa o HotSpot carregar o portal do ESP antes do login.

Confirme que o perfil usa o diretório HTML padrão:

```routeros
/ip hotspot profile print detail where name=hsprof1
```

Anote o valor de `html-directory`. No perfil criado pelo assistente costuma ser `hotspot`.

## Instalar a página de entrada

1. No WinBox, abra **Files** e localize a pasta indicada em `html-directory` (normalmente `hotspot`).
2. Baixe uma cópia do `login.html` atual para o computador, para poder restaurá-lo.
3. Envie o arquivo [`login.html`](login.html) deste projeto para essa pasta, substituindo o `login.html` existente. Não altere os outros arquivos da pasta.

## Testar

1. Se o celular ainda estiver autenticado com a conta de teste anterior, encerre a sessão pelo botão **Log out** do HotSpot ou desconecte-o da rede.
2. Reconecte o celular ao Wi-Fi. Se o portal não abrir sozinho, visite `http://192.168.88.1/login`.
3. O aviso servido pelo ESP deve aparecer dentro da página do MikroTik. Ao tocar em **Li o aviso e aceito participar**, o Monitor Serial do ESP deve registrar `consent_granted`; em seguida, o HotSpot deve autenticar a sessão temporária.
4. No MikroTik, confira a sessão com `/ip hotspot active print`. O usuário `T-...` é gerado pelo HotSpot e contém o identificador usado para o limite; não publique esse valor.
5. Depois da liberação, visite `http://192.168.88.253/` para usar as simulações do ESP e `http://192.168.88.253/admin` para abrir o painel do professor.

Sem um cabo de internet na porta WAN, este teste confirma o portal e a autenticação local, mas não fornece acesso à internet. Para testar navegação após o aceite, conecte o MikroTik à internet pela porta WAN.

## Reverter

No WinBox **Files**, restaure o `login.html` original que você baixou. Depois, restaure o método de login usado pelo assistente e remova a regra de Walled Garden:

```routeros
/ip hotspot profile set [find name=hsprof1] login-by=cookie,http-chap
/ip hotspot walled-garden ip remove [find where comment="Portal de consentimento ESP"]
```

A concessão DHCP estática do ESP pode permanecer. Ela mantém o IP reservado para a placa.
