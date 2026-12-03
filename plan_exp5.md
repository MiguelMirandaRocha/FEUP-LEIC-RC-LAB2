# Guia Exp 5: DNS, bancada 7

Ponto de partida: estado "Exp 4 completa" (NAT ligado, rotas para 172.16.1.0/24 nos 3 tuxes).
`[PRINT]` = tirar print do terminal / guardar captura para o relatório.
Guardar capturas em `capturas/`.

| Máquina | Interface | IP |
|---|---|---|
| tux3 | if_e1 / if_mng | 172.16.70.1 / 10.227.20.73 |
| tux4 | if_e1 / if_e2 / if_mng | 172.16.70.254 / 172.16.71.253 / 10.227.20.74 |
| tux2 | if_e1 / if_mng | 172.16.71.1 / 10.227.20.72 |
| Servidor DNS | services.netlab.fe.up.pt | 10.227.20.3 |
| Servidor FTP | ftp.netlab.fe.up.pt | 172.16.1.10 |

Nota: o servidor DNS (10.227.20.3) está na **rede de gestão** 10.227.20.0/24, ligada diretamente à `if_mng` de cada tux. As queries DNS **não passam pelo RC**: saem pela `if_mng`, que é onde se captura.

---

## 0. Confirmar o estado da Exp 4
No tux3, `ping -c 2 172.16.1.10` deve responder (NAT ligado).

## 1. Ver a configuração DNS atual
```bash
# tux3
ls -l /etc/resolv.conf
cat /etc/resolv.conf
```
Esperado: `/etc/resolv.conf` é um link para o systemd-resolved (`nameserver 127.0.0.53`). As queries vão para um resolver local, que depois as reencaminha. Com isto, a captura na `if_mng` não mostra a ligação direta tux → servidor DNS.

---

## 2. Passo 1: configurar o DNS nos 3 tuxes
O guião manda limpar o `/etc/resolv.conf` e pôr só o servidor DNS do lab:
```bash
# tux3, tux4 e tux2
echo "nameserver 10.227.20.3" | sudo tee /etc/resolv.conf
cat /etc/resolv.conf
```
`[PRINT]` `cat /etc/resolv.conf` (pergunta: como configurar o DNS num host). Basta o do tux3; os outros dois ficam iguais.

O `/etc/resolv.conf` é um link: o `tee` escreve no ficheiro do systemd-resolved, que o pode reescrever mais tarde (por exemplo, num reboot ou numa renovação de DHCP). Se o `nameserver 127.0.0.53` voltar, é só repetir o comando.

---

## 3. Passo 2: usar nomes
```bash
# tux3
ping -c 3 ftp.netlab.fe.up.pt
ping -c 3 services.netlab.fe.up.pt

# tux4 e tux2
ping -c 2 ftp.netlab.fe.up.pt
```
Esperado: `ftp.netlab.fe.up.pt` resolve para **172.16.1.10** e responde pelo caminho da Exp 4 (tux4 → RC com NAT). `services.netlab.fe.up.pt` resolve para 10.227.20.3.
`[PRINT]` terminal do tux3 com os pings por nome.

Opcional (o guião sugere o browser): abrir o Firefox no tux3 e ir a `www.fe.up.pt`.

---

## 4. Passo 3: ping a um nome novo da Internet com captura

### 4.1 Captura
Iniciar a captura no tux3, na **`if_mng`** (não na `if_e1`, porque o DNS sai pela `if_mng`). Filtro de visualização: `dns or icmp`.

### 4.2 Ping a um nome que o tux ainda não resolveu
```bash
# tux3
ping -c 3 www.wikipedia.org
```
Usar um nome que ainda não foi usado nesta sessão; se já foi, usar outro (por exemplo, `www.ietf.org`).

### 4.3 O que procurar no Wireshark
Esperado, por esta ordem:
1. **DNS Standard query** tux3 (10.227.20.73) → 10.227.20.3, UDP porta 53: uma query **A** (IPv4) e outra **AAAA** (IPv6) para `www.wikipedia.org`, com o mesmo Transaction ID no pedido e na resposta.
2. **DNS Standard query response** 10.227.20.3 → tux3: secção *Answers* com um **CNAME** (`dyna.wikimedia.org`) e um **A** com o IP (por exemplo 185.15.58.224) e o **TTL** do registo.
3. **ICMP Echo request/reply** para esse IP. Sai pela `if_mng` (default route via 10.227.20.254), não pelo RC.
4. **Queries PTR** (`x.x.x.x.in-addr.arpa`): o `ping` faz reverse lookup para escrever o nome nas linhas de resposta. Com `ping -n` não aparecem.

`[PRINT]` Wireshark com a lista `dns or icmp`.
`[PRINT]` Wireshark com a resposta DNS aberta (Queries + Answers: nome, tipo, classe, TTL, endereço).
Guardar `capturas/exp5_dns.pcapng`.

---

## 5. Fecho
- [ ] `capturas/exp5_dns.pcapng` + prints do `resolv.conf`, dos pings por nome e do Wireshark.
- [ ] Notas curtas (1 a 3 frases) para as perguntas do slide 18:
  - Como configurar o serviço DNS num host? (`/etc/resolv.conf` com `nameserver 10.227.20.3`)
  - Que pacotes troca o DNS e que informação transportam? (query/response UDP 53; Transaction ID, nome, tipo A/AAAA/CNAME/PTR, classe IN, respostas com TTL e endereço)
- Estado final "Exp 5 completa": estado da Exp 4 + `/etc/resolv.conf` com `nameserver 10.227.20.3` nos 3 tuxes. Teste: no tux3, `ping -c 2 ftp.netlab.fe.up.pt` responde. A Exp 6 precisa disto, porque a app de download resolve o `ftp.netlab.fe.up.pt` com `gethostbyname`.
