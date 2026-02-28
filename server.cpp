#define _WIN32_WINNT 0x0601

#include <winsock2.h>
#include <ws2tcpip.h>

#include <iostream>
#include <string>
#include <limits>
#include <sstream>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

struct Persona {
    string nombre;
    string dni;
    int edad;
    string telefono;
    string direccion;
};

static string generarReporte(const Persona& p) {
    ostringstream out;
    out << "====================================\r\n";
    out << "        REPORTE DE PERSONA\r\n";
    out << "====================================\r\n";
    out << "Nombre     : " << p.nombre << "\r\n";
    out << "DNI        : " << p.dni << "\r\n";
    out << "Edad       : " << p.edad << "\r\n";
    out << "Telefono   : " << p.telefono << "\r\n";
    out << "Direccion  : " << p.direccion << "\r\n";
    out << "====================================\r\n";
    return out.str();
}

int main(int argc, char* argv[]) {
    int port = 8080;
    if (argc >= 2) port = stoi(argv[1]);

    // 1) Iniciar Winsock
    WSADATA wsaData{};
    int wsa = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsa != 0) {
        cerr << "WSAStartup fallo. Codigo: " << wsa << "\n";
        return 1;
    }

    // 2) Crear socket
    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_fd == INVALID_SOCKET) {
        cerr << "socket() fallo. WSAGetLastError: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    // 3) Reutilizar puerto (opcional)
    BOOL opt = TRUE;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    // 4) Bind
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // 0.0.0.0
    addr.sin_port = htons((u_short)port);

    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cerr << "bind() fallo. WSAGetLastError: " << WSAGetLastError() << "\n";
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    // 5) Listen
    if (listen(server_fd, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "listen() fallo. WSAGetLastError: " << WSAGetLastError() << "\n";
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    cout << "Servidor escuchando en el puerto " << port << "...\n";
    cout << "Esperando conexion de un cliente...\n\n";

    // 6) Accept
    sockaddr_in client_addr{};
    int client_len = sizeof(client_addr);
    SOCKET client_fd = accept(server_fd, (sockaddr*)&client_addr, &client_len);

    if (client_fd == INVALID_SOCKET) {
        cerr << "accept() fallo. WSAGetLastError: " << WSAGetLastError() << "\n";
        closesocket(server_fd);
        WSACleanup();
        return 1;
    }

    // Mostrar IP del cliente
    char ipbuf[INET_ADDRSTRLEN]{};
    inet_ntop(AF_INET, &client_addr.sin_addr, ipbuf, sizeof(ipbuf));
    cout << "Cliente conectado desde " << ipbuf << ":" << ntohs(client_addr.sin_port) << "\n\n";

    // 7) Capturar 1 registro (en el servidor)
    Persona p;

    cout << "=== FORMULARIO DE REGISTRO (SERVER) ===\n\n";

    cout << "Nombre: ";
    getline(cin, p.nombre);

    cout << "DNI: ";
    getline(cin, p.dni);

    cout << "Edad: ";
    while (!(cin >> p.edad)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Edad invalida. Ingrese un numero: ";
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Telefono: ";
    getline(cin, p.telefono);

    cout << "Direccion: ";
    getline(cin, p.direccion);

    // 8) Generar reporte
    string reporte = generarReporte(p);

    // Mostrar reporte localmente también
    cout << "\n--- REPORTE GENERADO ---\n" << reporte << "\n";

    // 9) Enviar al cliente
    int total = 0;
    int len = (int)reporte.size();
    while (total < len) {
        int sent = send(client_fd, reporte.c_str() + total, len - total, 0);
        if (sent == SOCKET_ERROR) {
            cerr << "send() fallo. WSAGetLastError: " << WSAGetLastError() << "\n";
            break;
        }
        total += sent;
    }

    // 10) Cerrar
    closesocket(client_fd);
    closesocket(server_fd);
    WSACleanup();

    cout << "Reporte enviado. Conexion cerrada.\n";
    return 0;
}