#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_map>

#include <crow.h>
#include <cpr/cpr.h>

#define RESET "\033[0m"
#define BLACK "\033[30m"              /* Black */
#define RED "\033[31m"                /* Red */
#define GREEN "\033[32m"              /* Green */
#define YELLOW "\033[33m"             /* Yellow */
#define BLUE "\033[34m"               /* Blue */
#define MAGENTA "\033[35m"            /* Magenta */
#define CYAN "\033[36m"               /* Cyan */
#define WHITE "\033[37m"              /* White */
#define BOLDBLACK "\033[1m\033[30m"   /* Bold Black */
#define BOLDRED "\033[1m\033[31m"     /* Bold Red */
#define BOLDGREEN "\033[1m\033[32m"   /* Bold Green */
#define BOLDYELLOW "\033[1m\033[33m"  /* Bold Yellow */
#define BOLDBLUE "\033[1m\033[34m"    /* Bold Blue */
#define BOLDMAGENTA "\033[1m\033[35m" /* Bold Magenta */
#define BOLDCYAN "\033[1m\033[36m"    /* Bold Cyan */
#define BOLDWHITE "\033[1m\033[37m"   /* Bold White */

class ViewCarga;
class ViewStack;

struct AuthException : public std::runtime_error
{
    int http_code;
    AuthException(int code, const std::string &msg)
        : std::runtime_error(msg), http_code(code) {}
};

struct BadRequestError   : AuthException { BadRequestError(const std::string &m)   : AuthException(400, m) {} };
struct UnauthorizedError : AuthException { UnauthorizedError(const std::string &m) : AuthException(401, m) {} };
struct ForbiddenError    : AuthException { ForbiddenError(const std::string &m)    : AuthException(403, m) {} };
struct ServerError       : AuthException { ServerError(const std::string &m)       : AuthException(500, m) {} };

namespace Global
{
    namespace Widget
    {
        // Nombre de la vista activa (reemplaza v_main_stack->get_visible_child_name())
        extern std::string vista_actual;
        extern ViewStack *v_main_stack;
        extern std::string vista_actual;
        extern ViewCarga *v_view_carga;

        namespace Impresora
        {
            extern bool state_vizualizacion[6];
            extern std::atomic<bool> impresion_activa;
        } // namespace Impresora
    } // namespace Widget

    namespace User
    {
        extern std::string Current;
        extern int id;

        enum class Rol : uint16_t
        {
            Venta = 1,
            Pago,
            Carga,
            Retirada,
            Cambio_M,
            Cambio_A,
            Ingresos,
            Enviar_Casette,
            Retirar_Casette,
            Consulta_Efectivo,
            Mov_Pendientes,
            Consulta_Movimientos,
            Cierre_Faltantes,
            Estadisticas,
            Fianza,
            Mostrar_Reportes,
            Configuracion,
            Salir_Escritorio,
            Apagar_Equipo
        };
    } // namespace User

    namespace Utility
    {
        extern crow::json::wvalue obten_cambio(int &cambio, std::map<int, int> &reciclador, bool is_cambio = false);
        extern bool is_ok;
        extern int total_anterior(const std::map<int, int> &map);
        extern int find_position(const std::unordered_map<int, int> &index_map, int value);
    } // namespace Utility

    namespace System
    {
        extern std::string exec(const char *cmd);
        extern std::string formatTime(int seconds);
        extern void showNotify(const char *title, const char *subtitle, const char *type = nullptr);
        extern bool stob(const std::string &data);
    } // namespace System

    class Async
    {
    public:
        Async() = default;
        ~Async() = default;

        // Llamar una vez tras lv_init() para drenar tareas en el hilo de LVGL
        static void init_pump(uint32_t period_ms = 16);
        static void process_pending();
        static void post_to_gui(std::function<void()> func);

        // Compatibilidad con controladores existentes
        void on_dispatcher_emit();
        void dispatch_to_gui(std::function<void()> func);
    };

} // namespace Global