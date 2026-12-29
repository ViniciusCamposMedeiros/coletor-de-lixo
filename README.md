# Coletor de lixo inteligente

Firmware para ESP32 que mede o nível de 5 containers de lixo com sensores ultrassônicos e envia pela internet quais estão cheios.

Feito e testado no simulador Wokwi, com uma placa ESP32-S2: **[abrir a simulação](https://wokwi.com/projects/459697492020593665)**. Ainda não foi montado com peças reais.

![Circuito no Wokwi com cinco sensores ultrassônicos ligados a um ESP32](docs/circuito.png)

## Como funciona

1. O ESP32 mede a distância até o lixo em cada container.
2. Menos de 130 cm significa **cheio**; mais de 140 cm, **vazio**.
3. Entre 130 e 140 cm, o container mantém o estado anterior. Essa folga (histerese) evita que ele fique alternando quando o nível está no limite.
4. O estado só é aceito quando **três leituras seguidas concordam**. Depois de três tentativas sem acordo, o programa passa para o próximo container.
5. O resultado vai para uma tabela no Supabase por HTTPS.

Um sensor desconectado não trava o sistema: a leitura expira em 30 ms e os outros containers continuam sendo verificados.

## Ligações

| Container | TRIG | ECHO |
|---|---|---|
| 1 | 2 | 4 |
| 2 | 5 | 16 |
| 3 | 18 | 17 |
| 4 | 19 | 34 |
| 5 | 21 | 39 |

## Como rodar

1. Crie um projeto ESP32-S2 no Wokwi.
2. Substitua `sketch.ino` e `diagram.json` pelos arquivos deste repositório.
3. Inicie a simulação e clique em um sensor para mudar a distância.

Sem configurar o Supabase, as medições funcionam e o envio mostra erro no monitor serial.

Para enviar os dados, crie uma tabela com as colunas `id` (chave primária) e `status` (inteiro) e preencha `supabaseUrl` e `apiKey`. **Não use a chave secreta do Supabase nem publique o código com a chave preenchida.** Prefira a chave pública, com regras de acesso (RLS) na tabela.

## Limitações

- `setInsecure()` desliga a verificação do certificado HTTPS. Serve para simulação, não para uso real.
- O estado é enviado a cada ciclo, mesmo quando não mudou.
- Se o Wi-Fi não conectar ao ligar, o programa fica esperando.
- Em uma montagem real, o pino ECHO do HC-SR04 trabalha em 5 V e precisa de um divisor de tensão para o ESP32.

## Uso de IA

Escrevi a lógica de coleta (medição, histerese e confirmação das leituras) e a conexão Wi-Fi. Comecei a requisição HTTPS, travei e usei IA para continuar. A partir daí ela foi assumindo mais partes do código. Este README e os comentários do código também foram escritos com ajuda de IA.

## Licença

[MIT](LICENSE)
