#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>
#include <sqlite3.h>

using namespace std;

#define INVALID_SOCKET -1
#define CLOSE_SOCKET close

class Usuario {
private:
    string nombre;
    string usuario;
    string contrasena;
    string rol;

public:
    Usuario() = default;

    Usuario(string n, string u, string c, string r)
        : nombre(n), usuario(u), contrasena(c), rol(r) {}

    string getNombre()     const { return nombre; }
    string getUsuario()    const { return usuario; }
    string getContrasena() const { return contrasena; }
    string getRol()        const { return rol; }

    void setNombre(string n)     { nombre = n; }
    void setUsuario(string u)    { usuario = u; }
    void setContrasena(string c) { contrasena = c; }
    void setRol(string r)        { rol = r; }

    bool esValido() const {
        return !nombre.empty() && !usuario.empty() && !contrasena.empty() && !rol.empty();
    }
};

class BaseDatosSQL {
private:
    sqlite3* db;
    string rutaArchivo;
    bool conectada;

public:
    BaseDatosSQL(const string& ruta) : rutaArchivo(ruta), db(nullptr), conectada(false) {}
    ~BaseDatosSQL();

    bool conectar();
    void desconectar();

    bool guardarUsuario(const Usuario& u);
    bool actualizarUsuario(const Usuario& u);
    bool eliminarUsuario(const string& usuario);
    Usuario buscarUsuario(const string& usuario);
    vector<Usuario> listarUsuarios();
    bool existeUsuario(const string& usuario);
};

BaseDatosSQL::~BaseDatosSQL() {
    desconectar();
}

bool BaseDatosSQL::conectar() {
    int rc = sqlite3_open(rutaArchivo.c_str(), &db);
    if (rc != SQLITE_OK) {
        cerr << "[DB] Error al abrir: " << sqlite3_errmsg(db) << "\n";
        return false;
    }
    conectada = true;

    const char* sql =
        "CREATE TABLE IF NOT EXISTS usuarios ("
        " usuario TEXT PRIMARY KEY,"
        " nombre TEXT NOT NULL,"
        " contrasena TEXT NOT NULL,"
        " rol TEXT NOT NULL)";

    char* err = nullptr;
    rc = sqlite3_exec(db, sql, nullptr, nullptr, &err);
    if (rc != SQLITE_OK) {
        cerr << "[DB] Error al crear tabla: " << err << "\n";
        sqlite3_free(err);
        return false;
    }

    return true;
}

void BaseDatosSQL::desconectar() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
        conectada = false;
    }
}

bool BaseDatosSQL::guardarUsuario(const Usuario& u) {
    if (!conectada) return false;
    const char* sql = "INSERT INTO usuarios (usuario, nombre, contrasena, rol) VALUES (?, ?, ?, ?)";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, u.getUsuario().c_str(),    -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, u.getNombre().c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, u.getContrasena().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, u.getRol().c_str(),        -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool BaseDatosSQL::actualizarUsuario(const Usuario& u) {
    if (!conectada) return false;
    const char* sql = "UPDATE usuarios SET nombre = ?, contrasena = ?, rol = ? WHERE usuario = ?";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, u.getNombre().c_str(),     -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, u.getContrasena().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, u.getRol().c_str(),        -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, u.getUsuario().c_str(),    -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

bool BaseDatosSQL::eliminarUsuario(const string& usuario) {
    if (!conectada) return false;
    const char* sql = "DELETE FROM usuarios WHERE usuario = ?";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE;
}

Usuario BaseDatosSQL::buscarUsuario(const string& usuario) {
    Usuario vacio;
    if (!conectada) return vacio;

    const char* sql = "SELECT nombre, usuario, contrasena, rol FROM usuarios WHERE usuario = ?";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return vacio;

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);

    Usuario resultado;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        resultado.setNombre((const char*)sqlite3_column_text(stmt, 0));
        resultado.setUsuario((const char*)sqlite3_column_text(stmt, 1));
        resultado.setContrasena((const char*)sqlite3_column_text(stmt, 2));
        resultado.setRol((const char*)sqlite3_column_text(stmt, 3));
    }

    sqlite3_finalize(stmt);
    return resultado;
}

vector<Usuario> BaseDatosSQL::listarUsuarios() {
    vector<Usuario> lista;
    if (!conectada) return lista;

    const char* sql = "SELECT nombre, usuario, contrasena, rol FROM usuarios";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return lista;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Usuario u;
        u.setNombre((const char*)sqlite3_column_text(stmt, 0));
        u.setUsuario((const char*)sqlite3_column_text(stmt, 1));
        u.setContrasena((const char*)sqlite3_column_text(stmt, 2));
        u.setRol((const char*)sqlite3_column_text(stmt, 3));
        lista.push_back(u);
    }

    sqlite3_finalize(stmt);
    return lista;
}

bool BaseDatosSQL::existeUsuario(const string& usuario) {
    if (!conectada) return false;
    const char* sql = "SELECT COUNT(*) FROM usuarios WHERE usuario = ?";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, usuario.c_str(), -1, SQLITE_TRANSIENT);
    
    bool existe = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        existe = sqlite3_column_int(stmt, 0) > 0;
    }
    sqlite3_finalize(stmt);
    return existe;
}

class Servidor {
private:
    int puerto;
    int socketServidor;
    string carpetaPublic;
    BaseDatosSQL baseDatos;

    int crearSocket();
    string leerPeticionCompleta(int cliente);
    void enviarRespuesta(int cliente, const string& respuesta);

    string extraerMetodo(const string& peticion) const;
    string extraerRuta(const string& peticion) const;
    string extraerCuerpo(const string& peticion) const;
    string normalizarRuta(string ruta) const;
    string obtenerMIME(const string& ruta) const;
    string construirRespuesta(int codigo, const string& mime, const string& cuerpo) const;

    string manejarAPI(const string& ruta, const string& metodo, const string& cuerpo);
    string servirArchivo(const string& ruta) const;

    string leerArchivo(const string& ruta) const;
    string escaparJSON(const string& s) const;
    string extraerValorJSON(const string& json, const string& clave) const;
    Usuario parsearUsuario(const string& cuerpo) const;

public:
    Servidor(int p, string cp, string rutaBD)
        : puerto(p), socketServidor(INVALID_SOCKET), carpetaPublic(cp), baseDatos(rutaBD) {}

    ~Servidor();
    void ejecutar();
};

Servidor::~Servidor() {
    if (socketServidor != INVALID_SOCKET) {
        CLOSE_SOCKET(socketServidor);
    }
}

int Servidor::crearSocket() {
    socketServidor = socket(AF_INET, SOCK_STREAM, 0);
    if (socketServidor == INVALID_SOCKET) return INVALID_SOCKET;

    int opt = 1;
    setsockopt(socketServidor, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in dir;
    memset(&dir, 0, sizeof(dir));
    dir.sin_family = AF_INET;
    dir.sin_addr.s_addr = INADDR_ANY;
    dir.sin_port = htons(puerto);

    if (bind(socketServidor, (sockaddr*)&dir, sizeof(dir)) != 0) return INVALID_SOCKET;
    if (listen(socketServidor, 10) != 0) return INVALID_SOCKET;

    return socketServidor;
}

string Servidor::leerPeticionCompleta(int cliente) {
    string peticion;
    char buffer[4096];

    while (peticion.find("\r\n\r\n") == string::npos) {
        int n = recv(cliente, buffer, sizeof(buffer), 0);
        if (n <= 0) return peticion;
        peticion.append(buffer, n);
    }

    size_t posFin = peticion.find("\r\n\r\n");
    string cabeceras = peticion.substr(0, posFin);

    int contentLength = 0;
    size_t p = cabeceras.find("Content-Length:");
    if (p != string::npos) {
        size_t fin = cabeceras.find("\r\n", p);
        if (fin == string::npos) fin = cabeceras.size();
        string valor = cabeceras.substr(p + 15, fin - (p + 15));
        size_t i = valor.find_first_not_of(" \t");
        if (i != string::npos) valor = valor.substr(i);
        try { contentLength = stoi(valor); } catch (...) {}
    }

    size_t bodyInicio = posFin + 4;
    while (peticion.size() - bodyInicio < (size_t)contentLength) {
        int n = recv(cliente, buffer, sizeof(buffer), 0);
        if (n <= 0) break;
        peticion.append(buffer, n);
    }

    return peticion;
}

void Servidor::enviarRespuesta(int cliente, const string& respuesta) {
    send(cliente, respuesta.c_str(), respuesta.length(), 0);
}

string Servidor::extraerMetodo(const string& peticion) const {
    size_t fin = peticion.find("\r\n");
    string primera = peticion.substr(0, fin);
    size_t p = primera.find(' ');
    return (p != string::npos) ? primera.substr(0, p) : "";
}

string Servidor::extraerRuta(const string& peticion) const {
    size_t fin = peticion.find("\r\n");
    string primera = peticion.substr(0, fin);
    size_t p1 = primera.find(' ');
    if (p1 == string::npos) return "/";
    size_t p2 = primera.find(' ', p1 + 1);
    if (p2 == string::npos) return "/";
    return primera.substr(p1 + 1, p2 - p1 - 1);
}

string Servidor::extraerCuerpo(const string& peticion) const {
    size_t pos = peticion.find("\r\n\r\n");
    return (pos != string::npos) ? peticion.substr(pos + 4) : "";
}

string Servidor::normalizarRuta(string ruta) const {
    size_t q = ruta.find('?');
    if (q != string::npos) ruta = ruta.substr(0, q);
    size_t h = ruta.find('#');
    if (h != string::npos) ruta = ruta.substr(0, h);
    if (ruta == "/" || ruta.empty()) ruta = "/index.html";
    return ruta;
}

string Servidor::obtenerMIME(const string& ruta) const {
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".html") return "text/html; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".css")  return "text/css; charset=utf-8";
    if (ruta.size() >= 3 && ruta.substr(ruta.size() - 3) == ".js")   return "application/javascript; charset=utf-8";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".png")  return "image/png";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".jpg")  return "image/jpeg";
    if (ruta.size() >= 5 && ruta.substr(ruta.size() - 5) == ".jpeg") return "image/jpeg";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".gif")  return "image/gif";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".svg")  return "image/svg+xml";
    if (ruta.size() >= 4 && ruta.substr(ruta.size() - 4) == ".ico")  return "image/x-icon";
    return "text/plain; charset=utf-8";
}

string Servidor::construirRespuesta(int codigo, const string& mime, const string& cuerpo) const {
    string estado;
    switch (codigo) {
        case 200: estado = "200 OK"; break;
        case 201: estado = "201 Created"; break;
        case 204: estado = "204 No Content"; break;
        case 400: estado = "400 Bad Request"; break;
        case 404: estado = "404 Not Found"; break;
        case 405: estado = "405 Method Not Allowed"; break;
        case 409: estado = "409 Conflict"; break;
        case 415: estado = "415 Unsupported Media Type"; break;
        case 500: estado = "500 Internal Server Error"; break;
        default:  estado = "500 Internal Server Error";
    }

    return "HTTP/1.1 " + estado + "\r\n"
         + "Content-Type: " + mime + "\r\n"
         + "Content-Length: " + to_string(cuerpo.size()) + "\r\n"
         + "Access-Control-Allow-Origin: *\r\n"
         + "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
         + "Access-Control-Allow-Headers: Content-Type\r\n"
         + "Connection: close\r\n"
         + "\r\n"
         + cuerpo;
}

string Servidor::manejarAPI(const string& ruta, const string& metodo, const string& cuerpo) {
    if (metodo == "OPTIONS") return construirRespuesta(204, "text/plain", "");

    if (ruta == "/api/usuarios" && metodo == "GET") {
        vector<Usuario> lista = baseDatos.listarUsuarios();
        string json = "[";
        for (size_t i = 0; i < lista.size(); i++) {
            if (i > 0) json += ",";
            json += "{\"nombre\":\""    + escaparJSON(lista[i].getNombre())    + "\",";
            json += "\"usuario\":\""    + escaparJSON(lista[i].getUsuario())   + "\",";
            json += "\"rol\":\""        + escaparJSON(lista[i].getRol())       + "\"}";
        }
        json += "]";
        return construirRespuesta(200, "application/json; charset=utf-8", json);
    }
    else if (ruta == "/api/usuarios" && metodo == "POST") {
        Usuario u = parsearUsuario(cuerpo);
        if (!u.esValido()) return construirRespuesta(400, "application/json; charset=utf-8", "{\"error\":\"Datos inválidos\"}");
        if (baseDatos.existeUsuario(u.getUsuario())) return construirRespuesta(409, "application/json; charset=utf-8", "{\"error\":\"Usuario ya existe\"}");
        if (!baseDatos.guardarUsuario(u)) return construirRespuesta(500, "application/json; charset=utf-8", "{\"error\":\"Error de BD\"}");
        
        return construirRespuesta(201, "application/json; charset=utf-8", "{\"ok\":true}");
    }
    else if (ruta.rfind("/api/usuarios/", 0) == 0 && metodo == "PUT") {
        string usuario = ruta.substr(14);
        if (!baseDatos.existeUsuario(usuario)) return construirRespuesta(404, "application/json; charset=utf-8", "{\"error\":\"Usuario no encontrado\"}");
        
        Usuario u = parsearUsuario(cuerpo);
        u.setUsuario(usuario); 

        if (!u.esValido()) return construirRespuesta(400, "application/json; charset=utf-8", "{\"error\":\"Datos inválidos\"}");
        if (!baseDatos.actualizarUsuario(u)) return construirRespuesta(500, "application/json; charset=utf-8", "{\"error\":\"Error de BD\"}");
        
        return construirRespuesta(200, "application/json; charset=utf-8", "{\"ok\":true}");
    }
    else if (ruta.rfind("/api/usuarios/", 0) == 0 && metodo == "DELETE") {
        string usuario = ruta.substr(14);
        if (!baseDatos.existeUsuario(usuario)) return construirRespuesta(404, "application/json; charset=utf-8", "{\"error\":\"Usuario no encontrado\"}");
        if (!baseDatos.eliminarUsuario(usuario)) return construirRespuesta(500, "application/json; charset=utf-8", "{\"error\":\"Error de BD\"}");
        
        return construirRespuesta(200, "application/json; charset=utf-8", "{\"ok\":true}");
    }

    return construirRespuesta(405, "application/json; charset=utf-8", "{\"error\":\"Método no permitido\"}");
}

string Servidor::servirArchivo(const string& ruta) const {
    if (ruta.find("..") != string::npos) {
        return construirRespuesta(400, "text/plain; charset=utf-8", "Ruta no permitida");
    }

    string archivo = ruta.substr(1);
    string contenido = leerArchivo(carpetaPublic + archivo);

    if (contenido.empty() && carpetaPublic.empty()) {
        contenido = leerArchivo("Public/" + archivo);
    }

    if (contenido.empty()) {
        return construirRespuesta(404, "text/html; charset=utf-8", "<h1>404 - No encontrado</h1>");
    }

    string mime = obtenerMIME(archivo);
    return construirRespuesta(200, mime, contenido);
}

string Servidor::leerArchivo(const string& ruta) const {
    ifstream archivo(ruta, ios::binary);
    if (!archivo.is_open()) return "";
    ostringstream ss;
    ss << archivo.rdbuf();
    return ss.str();
}

string Servidor::escaparJSON(const string& s) const {
    string r;
    for (char c : s) {
        switch (c) {
            case '"':  r += "\\\""; break;
            case '\\': r += "\\\\"; break;
            case '\n': r += "\\n";  break;
            case '\r': r += "\\r";  break;
            case '\t': r += "\\t";  break;
            default:   r += c;
        }
    }
    return r;
}

string Servidor::extraerValorJSON(const string& json, const string& clave) const {
    string patron = "\"" + clave + "\"";
    size_t pos = json.find(patron);
    if (pos == string::npos) return "";

    size_t dosPuntos = json.find(':', pos + patron.length());
    if (dosPuntos == string::npos) return "";

    size_t i = dosPuntos + 1;
    while (i < json.length() && (json[i] == ' ' || json[i] == '\t')) i++;

    if (i >= json.length()) return "";

    if (json[i] == '"') {
        i++;
        string valor;
        while (i < json.length() && json[i] != '"') {
            if (json[i] == '\\' && i + 1 < json.length()) {
                i++;
                switch (json[i]) {
                    case 'n': valor += '\n'; break;
                    case 't': valor += '\t'; break;
                    case 'r': valor += '\r'; break;
                    case '"': valor += '"';  break;
                    case '\\': valor += '\\'; break;
                    default: valor += json[i];
                }
            } else {
                valor += json[i];
            }
            i++;
        }
        return valor;
    } else {
        string valor;
        while (i < json.length() && json[i] != ',' && json[i] != '}' && json[i] != ' ') {
            valor += json[i];
            i++;
        }
        return valor;
    }
}

Usuario Servidor::parsearUsuario(const string& cuerpo) const {
    Usuario u;
    u.setNombre(extraerValorJSON(cuerpo, "nombre"));
    u.setUsuario(extraerValorJSON(cuerpo, "usuario"));
    u.setContrasena(extraerValorJSON(cuerpo, "contrasena"));
    u.setRol(extraerValorJSON(cuerpo, "rol"));
    return u;
}

void Servidor::ejecutar() {
    if (!baseDatos.conectar()) {
        cerr << "No se pudo conectar a la BD\n";
        return;
    }

    if (crearSocket() == INVALID_SOCKET) {
        cerr << "No se pudo iniciar el servidor\n";
        return;
    }
    cout << "Servidor escuchando en http://localhost:" << puerto << "\n";

    while (true) {
        sockaddr_in clienteDir;
        socklen_t tam = sizeof(clienteDir);
        int cliente = accept(socketServidor, (sockaddr*)&clienteDir, &tam);
        if (cliente == INVALID_SOCKET) continue;

        string peticion = leerPeticionCompleta(cliente);
        if (peticion.empty()) {
            CLOSE_SOCKET(cliente);
            continue;
        }

        string metodo = extraerMetodo(peticion);
        string ruta   = normalizarRuta(extraerRuta(peticion));
        string cuerpo = extraerCuerpo(peticion);

        cout << "[REQ] " << metodo << " " << ruta << "\n";

        string respuesta;
        if (ruta.rfind("/api/", 0) == 0) {
            respuesta = manejarAPI(ruta, metodo, cuerpo);
        } else {
            respuesta = servirArchivo(ruta);
        }

        enviarRespuesta(cliente, respuesta);
        CLOSE_SOCKET(cliente);
    }
}

int main() {
    signal(SIGPIPE, SIG_IGN);
    Servidor servidor(8080, "", "data/sistema.db");
    servidor.ejecutar();
    return 0;
}