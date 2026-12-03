# Guia Exp 4: router comercial (RC) e NAT, bancada 7

Ponto de partida: estado "Exp 3 completa" (repor com `setup_ate_exp3.md`).
`[PRINT]` = tirar print do terminal / guardar captura para o relatório.
Guardar capturas em `logs/exp4/`.

| Máquina | Interface | IP |
|---|---|---|
| tux3 | if_e1 | 172.16.70.1 |
| tux4 | if_e1 / if_e2 | 172.16.70.254 / 172.16.71.253 |
| tux2 | if_e1 | 172.16.71.1 |
| RC | ether2 (bridge71) | 172.16.71.254 |
| RC | ether1 (rede do lab) | 172.16.1.71 |
| Servidor FTP | - | 172.16.1.10 |

---

## 0. Confirmar o estado da Exp 3
No tux3, `ping -c 2 172.16.71.1` deve responder.

## 1. Cabos e consola do RC
- **RC ether1 → P7.24** na régua (rede do lab 172.16.1.0/24; o guião diz PY.24, confirmar a etiqueta).
- **RC ether2 → switch ether16** (porta livre; já ocupadas: 12, 18, 23, 24).
- Consola: na régua, passar o cabo de **cross cons** de SW cons para a **consola do router (RC / MTIK cons)**. GTKterm a 115200, login `admin`, password vazia. Para voltar ao switch, trocar de novo.
- Reset do RC:
  ```
  /system reset-configuration
  ```
  Responder `y` e esperar que reinicie.

## 2. Configuração

### Switch (consola no switch)
```
/interface bridge port remove [find interface=ether16]
/interface bridge port add bridge=bridge71 interface=ether16
/interface bridge port print brief
```
`[PRINT]` portas das bridges.

### RC (consola no router)
```
/ip address add address=172.16.1.71/24 interface=ether1
/ip address add address=172.16.71.254/24 interface=ether2
/ip route add dst-address=172.16.70.0/24 gateway=172.16.71.253
/ip route add dst-address=0.0.0.0/0 gateway=172.16.1.254
/ip address print
/ip route print
/ip firewall nat print
```
`[PRINT]` `ip address print` + `ip route print` (pergunta: rota estática num router comercial).
`[PRINT]` `ip firewall nat print`: deve existir a regra 0 `srcnat masquerade`. Se não existir (só nesse caso; se adicionares uma 2.ª regra, o `disable 0` do 5.2 deixa de chegar):
```
/ip firewall nat add chain=srcnat action=masquerade out-interface=ether1
```

### Tuxes
```bash
# tux3
sudo route add -net 172.16.1.0/24 gw 172.16.70.254

# tux4
sudo route add -net 172.16.1.0/24 gw 172.16.71.254

# tux2
sudo route add -net 172.16.1.0/24 gw 172.16.71.254
```
`[PRINT]` `route -n` nos 3 tuxes.

---

## 3. Passo 3: tux3 faz ping a todas as interfaces
Iniciar captura no tux3 (Wireshark em if_e1, ou por ssh: `sudo tcpdump -i if_e1 -w exp4_ping_all.pcap`).
```bash
# tux3
ping -c 3 172.16.70.254
ping -c 3 172.16.71.253
ping -c 3 172.16.71.1
ping -c 3 172.16.71.254
ping -c 3 172.16.1.71
```
`[PRINT]` terminal com os 5 pings a responder.
`[PRINT]` Wireshark: guardar `logs/exp4/exp4_ping_all.pcapng`.

---

## 4. Passo 4: ICMP redirects no tux2

### 4.1 Desligar redirects
```bash
# tux2
sudo sysctl net.ipv4.conf.if_e1.accept_redirects=0
sudo sysctl net.ipv4.conf.all.accept_redirects=0
```

### 4.2 Usar o RC como gateway para 172.16.70.0/24
```bash
# tux2
sudo route del -net 172.16.70.0/24 gw 172.16.71.253
sudo route add -net 172.16.70.0/24 gw 172.16.71.254
route -n
```
`[PRINT]` `route -n`.

### 4.3 Ping ao tux3 com captura no tux2
```bash
# tux2
ping -c 5 172.16.70.1
```
Esperado: ECHO vai tux2 → RC → tux4 → tux3 (MAC destino = RC); REPLY volta tux3 → tux4 → tux2 (MAC origem = tux4). O RC envia ICMP Redirect mas o tux2 ignora.
`[PRINT]` Wireshark com os MACs de um ECHO, de uma REPLY e o pacote Redirect. Guardar `exp4_via_rc.pcapng`.

### 4.4 Traceroute via RC
```bash
# tux2
traceroute -n 172.16.70.1
```
Esperado: 172.16.71.254 → 172.16.71.253 → 172.16.70.1.
`[PRINT]` traceroute.

### 4.5 Voltar a usar o tux4 e traceroute
```bash
# tux2
sudo route del -net 172.16.70.0/24 gw 172.16.71.254
sudo route add -net 172.16.70.0/24 gw 172.16.71.253
traceroute -n 172.16.70.1
```
Esperado: 172.16.71.253 → 172.16.70.1.
`[PRINT]` traceroute.

### 4.6 Aceitar redirects sem rota pelo tux4
```bash
# tux2
sudo route del -net 172.16.70.0/24 gw 172.16.71.253
sudo route add -net 172.16.70.0/24 gw 172.16.71.254
sudo sysctl net.ipv4.conf.if_e1.accept_redirects=1
sudo sysctl net.ipv4.conf.all.accept_redirects=1
sudo ip route flush cache
```
Iniciar captura no tux2, depois:
```bash
ping -c 5 172.16.70.1
ip route get 172.16.70.1
traceroute -n 172.16.70.1
```
Esperado: o 1º ECHO vai para o RC, o RC manda ICMP Redirect (gateway 172.16.71.253) e os ECHO seguintes vão diretos para o tux4. `ip route get` deve mostrar `via 172.16.71.253`.
`[PRINT]` Wireshark com o Redirect e a mudança do MAC destino. Guardar `exp4_redirect.pcapng`.
`[PRINT]` `ip route get` + traceroute.

Se o redirect não for aceite (continua a ir pelo RC), pode ser o `secure_redirects`:
```bash
sudo sysctl net.ipv4.conf.all.secure_redirects=0
sudo sysctl net.ipv4.conf.if_e1.secure_redirects=0
sudo ip route flush cache
```
e repetir.

### 4.7 Repor o estado
```bash
# tux2
sudo route del -net 172.16.70.0/24 gw 172.16.71.254
sudo route add -net 172.16.70.0/24 gw 172.16.71.253
sudo sysctl net.ipv4.conf.if_e1.accept_redirects=0
sudo sysctl net.ipv4.conf.all.accept_redirects=0
```

---

## 5. Passos 5 a 7: NAT

### 5.1 Com NAT
Captura no tux3, depois:
```bash
# tux3
ping -c 3 172.16.1.10
```
Deve responder. `[PRINT]` terminal. Guardar `exp4_nat_on.pcapng`.

### 5.2 Desligar o NAT
```
# RC
/ip firewall nat disable 0
/ip firewall nat print
```
`[PRINT]` **todas** as regras srcnat marcadas com X. Se houver mais do que uma (ex.: regra 1 `out-interface=ether1` adicionada à mão), desativar também: `/ip firewall nat disable 1`. Uma regra ativa chega para o NAT continuar a funcionar.

### 5.3 Sem NAT
Captura no tux3, depois:
```bash
# tux3
ping -c 3 172.16.1.10
```
Sem resposta. Porquê: o pacote chega ao servidor com origem 172.16.70.1 (rede privada que ele não conhece); a resposta vai para o gateway do servidor (172.16.1.254), que não tem rota para 172.16.70.0/24, e perde-se.
`[PRINT]` terminal (100% packet loss) + Wireshark (só ECHO request, sem reply). Guardar `exp4_nat_off.pcapng`.

### 5.4 Voltar a ligar o NAT (necessário para as Exp 5 e 6)
```
# RC
/ip firewall nat enable 0   # basta uma regra masquerade ativa
```
No tux3, `ping -c 2 172.16.1.10` deve responder outra vez.

---

## 6. Fecho
- [ ] `logs/exp4/`: `exp4_ping_all`, `exp4_via_rc`, `exp4_redirect`, `exp4_nat_on`, `exp4_nat_off` + prints do terminal.
- [ ] Notas curtas (1 a 3 frases) para as perguntas do slide 17:
  - Como configurar uma rota estática num router comercial?
  - Que caminhos seguem os pacotes com e sem ICMP redirect, e porquê?
  - Como configurar NAT num router comercial?
  - O que faz o NAT?
  - O que acontece quando o tux3 faz ping ao servidor FTP com o NAT desligado? Porquê?
- Estado final "Exp 4 completa": NAT ligado; rotas para 172.16.1.0/24 nos 3 tuxes; tux2 usa o tux4 para 172.16.70.0/24; RC com rota para 172.16.70.0/24 e default para 172.16.1.254.
