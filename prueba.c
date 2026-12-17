#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    // Prueba cambiar esta cadena (ej: "123.45abc", "  -9.8 + 2", "hola", "1e4 metros")
    const char *texto = "45.75 + 10";
    char *fin = NULL;

    // 1. Llamamos a strtod pasando el inicio del texto y la direccion de 'fin'
    double numero = strtod(texto, &fin);

    // 2. Calculamos cuantos caracteres avanzo restando las direcciones de memoria
    long caracteresLeidos = fin - texto;

    printf("Cadena original:    \"%s\"\n", texto);
    printf("Numero extraido:    %.10g\n", numero);
    printf("Caracteres leidos:  %ld\n", caracteresLeidos);
    printf("Caracter donde paro: '%c' (indice %ld)\n", *fin, caracteresLeidos);
    printf("Resto de la cadena: \"%s\"\n", fin);

    // 3. Como detectar si NO habia ningun numero al inicio
    if (fin == texto)
    {
        printf("\n[Aviso] No se encontro ningun numero valido al principio.\n");
    }

    return EXIT_SUCCESS;
}
