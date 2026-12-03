# Guia Exp 6: ligações TCP, bancada 12

Ponto de partida: estado "Exp 5 completa" (NAT ligado no RC, rotas para 172.16.1.0/24 nos 3 tuxes, `nameserver 10.227.20.3` no `/etc/resolv.conf`).
`[PRINT]` = tirar print do terminal / guardar captura para o relatório.
Guardar capturas em `capturas/` e prints em `prints/` (continuar em 39).

| Máquina | Interface | IP |
|---|---|---|
| tux3 (Tux123) | if_e1 / if_mng | 172.16.120.1 / 10.227.20.123 |
| tux4 (Tux124) | if_e1 / if_e2 | 172.16.120.254 / 172.16.121.253 |
| tux2 (Tux122) | if_e1 / if_mng | 172.16.121.1 / 10.227.20.122 |
| RC | ether2 / ether1 | 172.16.121.254 / 172.16.1.121 |
| Servidor FTP | ftp.netlab.fe.up.pt | 172.16.1.10 (ProFTPD) |

Ficheiros no servidor (raiz do anónimo; o `rcom:rcom` vê-os em `ftp/`):

| Ficheiro | Tamanho | Uso |
|---|---|---|
| `pipe.txt` | 141 B | teste rápido |
| `ubuntu-24.04.2-desktop-amd64.iso` | 786 432 B (MD5 `8870d2bb25d16ebdae9f7924aac8ea1c`) | passos 1 a 4 |
| `ubuntu-26.04-desktop-amd64.iso` | 6,5 GB | passo 5 (interrompido a meio) |

Notas:
- A app já está compilada em `~/rc_download/bin/download` no tux3 e no tux2 (cópia de `src/` + `Makefile`, testada a 2026-12-03: anónimo e `rcom:rcom` funcionam).
- O débito medido tux3 → servidor é ~11 MB/s (~90 Mbit/s): o ISO de 6,5 GB demora ~10 min, por isso no passo 5 interrompe-se com Ctrl+C.
- O tráfego passa pelo tux4 e pelo RC com NAT; na captura do tux3 aparece 172.16.120.1 ↔ 172.16.1.10.

---

## 0. Confirmar o estado da Exp 5
```bash
# tux3
ping -c 2 ftp.netlab.fe.up.pt
```
Deve resolver para 172.16.1.10 e responder.

---

## 1. Passo 1: compilar a app no tux3
```bash
# tux3
cd ~/rc_download
make
ls -l bin/download
```
(Se a pasta não existir: copiar `src/` e `Makefile` do repo para o tux, ou fazer `git clone`.)
`[PRINT 39]` `make` + `ls -l bin/download`.

---

## 2. Passos 2 e 3: download com captura
1. No tux3, abrir o Wireshark em **`if_e1`** e começar a capturar.
2. Correr a app numa pasta temporária:
   ```bash
   # tux3
   mkdir -p /tmp/exp6 && cd /tmp/exp6
   ~/rc_download/bin/download ftp://ftp.netlab.fe.up.pt/ubuntu-24.04.2-desktop-amd64.iso
   ```
3. Verificar o ficheiro:
   ```bash
   ls -l ubuntu-24.04.2-desktop-amd64.iso      # 786432 bytes
   md5sum ubuntu-24.04.2-desktop-amd64.iso     # 8870d2bb25d16ebdae9f7924aac8ea1c
   ```
4. Parar a captura e guardar `capturas/exp6_download.pcapng`.

`[PRINT 40]` terminal com o output da app (220, USER/PASS, TYPE I, PASV 227, RETR 150, 226, QUIT 221, "Success") + `ls -l` + `md5sum`.

(Opcional, para mostrar que a app também faz login: repetir com `ftp://rcom:rcom@ftp.netlab.fe.up.pt/ftp/pipe.txt`.)

---

## 3. Passo 4: análise no Wireshark (`exp6_download.pcapng`)

### 3.1 As duas ligações TCP
Filtro: `tcp.flags.syn==1 || tcp.flags.fin==1 || ftp`
Esperado:
- **Controlo**: tux3:porta efémera → 172.16.1.10:**21**. Leva os comandos e respostas FTP.
- **Dados**: tux3:outra porta → 172.16.1.10:**porta do 227** (p1*256+p2). Abre depois do PASV e fecha no fim do ficheiro (o servidor manda FIN primeiro).

`[PRINT 41]` lista com os SYN / SYN-ACK / ACK das duas ligações e os FIN do fim (fases: estabelecimento, dados, terminação).

### 3.2 Informação na ligação de controlo
Filtro: `ftp`
`[PRINT 42]` lista com 220, USER, 331, PASS, 230, TYPE I, 200, PASV, 227 (mostra IP e porta), RETR, 150, 226, QUIT, 221.
Alternativa: botão direito num pacote FTP → *Follow* → *TCP Stream* (mostra o diálogo todo em texto).

### 3.3 ARQ (números de sequência e ACKs)
Filtro: `tcp.stream eq <stream dos dados>` (ver o nº no pacote do RETR/dados).
Abrir um segmento de dados e um ACK e ver: **Sequence Number**, **Acknowledgment Number**, **Window**, **flags**, `[Bytes in flight]`.
Procurar também: `tcp.analysis.flags` (retransmissões, dup ACKs; se não houver nenhuma, também é resultado: a transferência correu sem perdas).
`[PRINT 43]` detalhe de um segmento de dados e do ACK correspondente (Seq/Ack/Win).

### 3.4 Controlo de congestionamento
*Statistics → TCP Stream Graphs → Stevens* (ou *tcptrace*) na ligação de dados.
Esperado: arranque em **slow start** (a curva acelera, mais segmentos por RTT), depois passa a crescer ~linearmente.
`[PRINT 44]` gráfico Stevens/tcptrace.
`[PRINT 45]` *Statistics → I/O Graphs* (ou *TCP Stream Graphs → Throughput*), débito ao longo do tempo.

Nota: com 786 KB a ~90 Mbit/s a transferência dura ~70 ms; vê-se o slow start mas não um regime longo. O regime longo vê-se no passo 5.

---

## 4. Passo 5: dois downloads em simultâneo
Objetivo: ver o débito da ligação do tux3 a cair quando o tux2 começa um segundo download.

1. No tux3, começar a captura em `if_e1`. Para a captura não ficar com centenas de MB, limitar o tamanho de cada pacote:
   - Wireshark: *Capture → Options → Snaplen* = **96** bytes; ou
   - terminal: `sudo tcpdump -i if_e1 -s 96 -w /tmp/exp6_two.pcap`
2. No tux3:
   ```bash
   cd /tmp/exp6
   ~/rc_download/bin/download ftp://ftp.netlab.fe.up.pt/ubuntu-26.04-desktop-amd64.iso
   ```
3. Esperar **~10 s** e, no tux2:
   ```bash
   mkdir -p /tmp/exp6 && cd /tmp/exp6
   ~/rc_download/bin/download ftp://ftp.netlab.fe.up.pt/ubuntu-26.04-desktop-amd64.iso
   ```
4. Esperar **~15 s** com os dois a correr, depois **Ctrl+C no tux2**, esperar mais ~10 s e **Ctrl+C no tux3**.
5. Parar a captura e guardar `capturas/exp6_two_downloads.pcapng`.
6. Apagar os ficheiros parciais (a app não apaga o ficheiro quando é morta com Ctrl+C):
   ```bash
   rm -rf /tmp/exp6     # no tux3 e no tux2
   ```

`[PRINT 46]` terminais do tux3 e do tux2 com os dois downloads a correr.
`[PRINT 47]` *Statistics → I/O Graphs* da captura do tux3 (intervalo 100 ms ou 1 s; filtro da ligação de dados), onde se vê o débito a ~11 MB/s, depois a cair (~metade) enquanto o tux2 também descarrega, e a voltar a subir depois do Ctrl+C no tux2.
(Opcional) *TCP Stream Graphs → Throughput* da ligação de dados.

Esperado: as duas ligações partilham o mesmo gargalo (o caminho tux4 → RC → servidor). O controlo de congestionamento do TCP faz cada ligação reduzir a janela quando há perdas/atrasos, e o débito do tux3 desce para ~metade enquanto as duas coexistem.

---

## 5. Fecho
- [ ] `capturas/exp6_download.pcapng`, `capturas/exp6_two_downloads.pcapng` + prints 39 a 47.
- [ ] Ficheiros parciais apagados em `/tmp/exp6` no tux3 e no tux2.
- [ ] Notas curtas (1 a 3 frases) para as perguntas do slide 21:
  - Quantas ligações TCP abre a app? (2: controlo na porta 21 e dados na porta dada pelo PASV)
  - Em que ligação vai a informação de controlo FTP? (na de controlo, porta 21)
  - Fases de uma ligação TCP? (estabelecimento com SYN/SYN-ACK/ACK, transferência de dados, terminação com FIN/ACK)
  - Como funciona o ARQ do TCP? Campos relevantes? (Seq, Ack, Window, flags; ACKs cumulativos, retransmissão por timeout ou 3 dup ACKs; ver no log)
  - Como funciona o controlo de congestionamento? Como evoluiu o débito? (slow start, congestion avoidance, reação a perdas; comparar com o gráfico)
  - O débito é perturbado por uma 2.ª ligação? Como? (sim, desce para ~metade enquanto partilham o gargalo e recupera depois)
