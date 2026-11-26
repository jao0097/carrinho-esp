# Carrinho ESP32 controlado pelo celular

ESP32 DevKit V1 + ponte H L298N + 4 motores DC. O controle é feito pelo navegador do celular: o ESP32 cria a própria rede Wi-Fi e você não precisa instalar nenhum app.

![Diagrama de ligação](docs/diagrama.png)

## Materiais

| Item | Obs. |
|---|---|
| ESP32 DevKit V1 | |
| Ponte H L298N (módulo vermelho) | aguenta 2 A por canal, o suficiente para 2 motores TT em cada lado |
| 4 motores DC (amarelos "TT", 3–6 V) | |
| Bateria **7,4 V**: 2× 18650 em série (recomendado) | ou 6 pilhas AA (9 V). **Não use bateria de 9 V quadrada**, porque ela não aguenta a corrente dos motores |
| Chave liga/desliga | no fio + da bateria |
| Protoboard + jumpers (macho-macho e macho-fêmea) | |

## Ligações

### Motores → L298N (2 motores por lado, em paralelo)
- **M1 (esq. frente) + M2 (esq. trás)** → bornes **OUT1 / OUT2**
- **M3 (dir. frente) + M4 (dir. trás)** → bornes **OUT3 / OUT4**
- "Em paralelo" quer dizer que os dois fios do M1 e os dois fios do M2 vão juntos no mesmo par de bornes.

### L298N → ESP32
| L298N | ESP32 | Função |
|---|---|---|
| ENA | D14 | velocidade (PWM) do lado esquerdo |
| IN1 | D27 | sentido do lado esquerdo |
| IN2 | D26 | sentido do lado esquerdo |
| IN3 | D25 | sentido do lado direito |
| IN4 | D33 | sentido do lado direito |
| ENB | D32 | velocidade (PWM) do lado direito |

No ESP32 esses 6 pinos ficam um ao lado do outro (D32, D33, D25, D26, D27, D14), o que facilita a montagem.

### Alimentação
| De | Para |
|---|---|
| Bateria **+** → chave | **12V** do L298N |
| Bateria **−** | **GND** do L298N |
| **5V** do L298N | **VIN** do ESP32 |
| **GND** do L298N | **GND** do ESP32 |

### Jumpers do L298N
- **Jumper 5V (perto dos bornes azuis): MANTER**, porque é ele que gera os 5 V que alimentam o ESP32. Só vale para bateria de até 12 V.
- **Jumpers ENA e ENB: RETIRAR**, para que os pinos D14/D32 controlem a velocidade. Os fios vão no pino de baixo/de dentro, que fica mais perto do chip. Se o motor não girar, troque o fio para o outro pino do par.

## Dicas para a protoboard
- O ESP32 DevKit V1 é largo: numa protoboard comum ele ocupa quase toda a largura e sobra só 1 furo de um dos lados. Saídas:
  1. usar **duas protoboards lado a lado**, com o ESP32 encaixado no meio delas; **ou**
  2. ligar **jumpers macho-fêmea direto nos pinos** do ESP32 e usar a protoboard só para distribuir GND/5V.
- Use uma trilha lateral da protoboard como **barramento de GND**, juntando o GND da bateria, do L298N e do ESP32.
- Os fios da bateria e dos motores devem ir **direto nos bornes do L298N** e não passar pela protoboard, que não aguenta muita corrente.

## Código

Arquivo: [`carrinho_esp32/carrinho_esp32.ino`](carrinho_esp32/carrinho_esp32.ino)

1. Arduino IDE → *Preferências* → URLs adicionais:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. *Gerenciador de placas* → instale **esp32 (Espressif)**.
3. Placa: **ESP32 Dev Module**. Grave o código pelo USB.
   - Se aparecer "Connecting...." e travar, segure o botão **BOOT** do ESP32 até começar a gravar.
   - **Grave com a bateria desligada** (chave em OFF).

## Como usar
1. Ligue a chave.
2. No celular, entre na rede Wi-Fi **Carrinho-ESP32** (senha **12345678**).
3. Abra o navegador em **http://192.168.4.1**.
4. Segure as setas para andar. Ao soltar, o carrinho para. O controle deslizante ajusta a velocidade.

Por segurança, se o celular perder a conexão, o carrinho para sozinho em 0,5 s.

## Problemas comuns
| Sintoma | Solução |
|---|---|
| Um motor gira ao contrário | Inverta os 2 fios **desse** motor no borne |
| Um lado inteiro anda ao contrário | Inverta IN1↔IN2 (ou IN3↔IN4), ou os fios OUT do lado |
| Esquerda/direita trocadas | Troque os motores de lado: OUT1/2 ↔ OUT3/4 |
| ESP32 reinicia quando os motores ligam | Bateria fraca. Use 18650 carregadas e confira o GND comum |
| Motores fracos, mas o ESP32 liga | O L298N "come" ~2 V. Use bateria de 7,4 V ou mais |
| Nada acontece | Confira se tirou os jumpers ENA/ENB e se o GND está em comum |
