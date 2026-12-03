# Setup rápido, bancada 7

Cada experiência acrescenta só o que falta à anterior.
Para chegar ao estado de uma experiência, corre todos os blocos até ela.

**Para trabalhar só a partir do tux2:** usa o GTKterm para o switch e ssh para os outros tuxes:
TUX3 - `ssh -x netedu@10.227.20.73`
TUX4 - `ssh -x netedu@10.227.20.74`

## 0. Reset
- Na régua, ligar **SW cons** (patch 2) a **cross cons**, e **cross pc** (patch 7) à porta série do tux2.
- No GTKterm, login com `admin` (password vazia) e correr:
  ```
  /system reset-configuration
  ```
  Responder `y` e esperar que o switch reinicie.
- Nos 3 tuxes (o `systemctl restart networking` **não** apaga IPs/rotas postos com `ifconfig`/`route`):
  ```bash
  sudo ip addr flush dev if_e1; sudo ip addr flush dev if_e2; sudo ip neigh flush all
  ```

---

## Exp 1: tux3 e tux4 na mesma rede
**Cabos:** TUX73 E1 → ether18 · TUX74 E1 → ether24

```bash
# tux3
sudo ifconfig if_e1 172.16.70.1/24

# tux4
sudo ifconfig if_e1 172.16.70.254/24
```
**Teste:** no tux3, `ping -c 2 172.16.70.254` deve responder.

---

## Exp 2: duas bridges
**Cabos:** TUX72 E1 → ether12
> ⚠️ Se o prompt da MikroTik mostrar `>>` e auto-completar tudo, está em modo hotlock: desliga com **Ctrl+V** (ou F7).


```bash
# tux2
sudo ifconfig if_e1 172.16.71.1/24
```
```
# switch
/interface bridge add name=bridge70
/interface bridge add name=bridge71
/interface bridge port remove [find interface=ether18]
/interface bridge port remove [find interface=ether24]
/interface bridge port remove [find interface=ether12]
/interface bridge port add bridge=bridge70 interface=ether18
/interface bridge port add bridge=bridge70 interface=ether24
/interface bridge port add bridge=bridge71 interface=ether12
```
**Teste:** no tux3, `ping -c 2 172.16.71.1` **não** deve responder.

---

## Exp 3: tux4 como router
**Cabos:** TUX74 E2 → ether23

```
# switch
/interface bridge port remove [find interface=ether23]
/interface bridge port add bridge=bridge71 interface=ether23
```
```bash
# tux4
sudo ifconfig if_e2 172.16.71.253/24
sudo sysctl net.ipv4.ip_forward=1
sudo sysctl net.ipv4.icmp_echo_ignore_broadcasts=0
sudo iptables -P FORWARD ACCEPT
sudo iptables -F FORWARD

# tux3
sudo route add -net 172.16.71.0/24 gw 172.16.70.254

# tux2
sudo route add -net 172.16.70.0/24 gw 172.16.71.253
```

**Teste:** no tux3, `ping -c 2 172.16.71.1` deve responder.

