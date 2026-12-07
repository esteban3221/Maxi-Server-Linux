#include "model/usuarios.hpp"

#include <stdexcept>

Usuarios::Usuarios() = default;
Usuarios::~Usuarios() = default;

std::vector<std::shared_ptr<MUsuarios>> Usuarios::get_usuarios()
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM usuarios");

    std::vector<std::shared_ptr<MUsuarios>> m_list;
    if (!contenedor_data || !contenedor_data->contains("id"))
        return m_list;

    const size_t n = contenedor_data->at("id").size();
    m_list.reserve(n);

    for (size_t i = 0; i < n; ++i)
    {
        m_list.push_back(MUsuarios::create(
            static_cast<size_t>(std::stoull(contenedor_data->at("id")[i])),
            contenedor_data->at("username")[i],
            contenedor_data->at("password")[i]));
    }

    return m_list;
}

std::shared_ptr<MUsuarios> Usuarios::get_usuarios(int id)
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM usuarios WHERE id = ?", id);
    if (contenedor_data && contenedor_data->contains("id") && !contenedor_data->at("id").empty())
    {
        return MUsuarios::create(
            static_cast<size_t>(std::stoull(contenedor_data->at("id")[0])),
            contenedor_data->at("username")[0],
            "" /* No se regresa el password */);
    }
    return MUsuarios::create(0, "", "");
}

std::pair<int, std::string> Usuarios::existe_usuario(const std::string &pass) const
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM usuarios WHERE password = ?", pass.c_str());

    if (!contenedor_data || !contenedor_data->contains("id") || contenedor_data->at("id").empty())
        return {0, ""};

    return {std::stoi(contenedor_data->at("id")[0]), contenedor_data->at("username")[0]};
}

size_t Usuarios::insert_usuario(const std::shared_ptr<MUsuarios> &usuario)
{
    auto &database = Database::getInstance();
    auto contenedor_data = database.sqlite3->command("SELECT * FROM usuarios WHERE username = ? LIMIT 1", usuario->m_usuario.c_str());

    if (contenedor_data && !contenedor_data->empty())
        throw std::runtime_error("El usuario ya existe");

    database.sqlite3->command(
        "INSERT INTO usuarios VALUES(null,?,?)",
        usuario->m_usuario.c_str(),
        usuario->m_passsword.c_str());

    contenedor_data = database.sqlite3->command("SELECT id FROM usuarios ORDER BY id DESC LIMIT 1");
    return static_cast<size_t>(std::stoull(contenedor_data->at("id")[0]));
}

void Usuarios::update_usuario(const std::shared_ptr<MUsuarios> &usuario)
{
    auto &database = Database::getInstance();
    database.sqlite3->command(
        "UPDATE usuarios SET username = ?, password = ? WHERE id = ?",
        usuario->m_usuario.c_str(),
        usuario->m_passsword.c_str(),
        usuario->m_id);
}

void Usuarios::delete_usuario(const std::shared_ptr<MUsuarios> &usuario)
{
    auto &database = Database::getInstance();
    database.sqlite3->command("DELETE FROM usuarios WHERE id = ?", usuario->m_id);
    database.sqlite3->command("DELETE FROM usuario_roles WHERE id_usuario = ?", usuario->m_id);
}