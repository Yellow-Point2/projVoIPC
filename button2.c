#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

int agi_get_data(const char *audio_file, int timeout_ms, int max_digits) {
	char response[256];
	int result = -1; // -1 significa que ele não carregou em nada

	// Comando para tocar um ficheiro e esperar por dígitos DTMF
	printf("GET DATA %s %d %d\n", audio_file, timeout_ms, max_digits);
	fgets(response, sizeof(response), stdin);

    // O Asterisk responde algo como: "200 result=52"
	if (strstr(response, "result=") != NULL) {
		sscanf(strstr(response, "result=") + 7, "%d", &result);
	}
	return result;
}
// Função para ditar os números (agora void porque não precisa devolver nada)
void agi_say_number(int number) {
    char response[256];
    printf("SAY NUMBER %d \"\"\n", number);
    fgets(response, sizeof(response), stdin);
}

int main()
{
	/*Forçar a escrita imediata no stdout. Se houver buffer O ASTERISK bloqueia a chamada*/
	setvbuf(stdout, NULL, _IONBF, 0);

	char env_line[1024];
	/*Lê e descarta os cabeçalhos de ambiente que o Asterisk injeta via stdin no arranque*/
	while(fgets(env_line, sizeof(env_line), stdin)){
		if(env_line[0] == '\n' || env_line[0] == '\r') break;
	}

	/*Declaração das variáveis*/
	int Altitude = 2350;
	int Velocidade = -470;
	int Combostivel = 600;
	int burn = 0;
	int time_interval = 1;
	double g = -5;

	do{
 		/*Diz a Altitude atual*/
		agi_say_number((int)Altitude);

		/*Toca um 'beep', espera 10s por até 2 digitos*/
		burn = agi_get_data("data", 10000,2);

		/*Se não for clicado em anda nos 10s, o burn fica 0*/
		if(burn == -1) burn=0;
		/*Regras do jogo*/
		if(burn >75) burn = 75;
		if(burn < 0) burn = 0;
		if(burn >Combostivel) burn = Combostivel;


		Combostivel -= burn;
		Altitude = Altitude + Velocidade * time_interval + (burn+g) * time_interval * time_interval /2.0;

		if (Altitude < 0) {
            break; // Ocorreu uma colisão
        }
	Velocidade = Velocidade + (burn + g) * time_interval;
	} while(Altitude>0 && Combostivel >0);

	/*Avaliação da Aterragem*/
	if (Altitude == 0 && Velocidade == 0) {
        // Sucesso
        printf("STREAM FILE auth-thankyou \"\"\n"); // Toca um som simpático de fábrica
        fgets(env_line, sizeof(env_line), stdin);
        agi_say_number(Combostivel); // Diz quanto combustível sobrou
    } else {
        // Queda Livre / Colisão
        if (Combostivel <= 0) {
            Velocidade = -sqrt(Velocidade * Velocidade - 2 * g * Altitude);
        }
        printf("STREAM FILE pbx-invalid \"\"\n"); // Toca um som de erro
        fgets(env_line, sizeof(env_line), stdin);
        agi_say_number((int)abs(Velocidade)); // Diz a velocidade da colisão
    }

    return 0;
}
