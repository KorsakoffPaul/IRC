/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Oper.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/07 08:51:54 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

std::string get_name(std::string args)
{
    std::string name;
    size_t i = 0;

    // Récupère tous les caractères avant le premier espace comme étant le nom
    while (args[i] != ' ' && i < args.size())
    {
        name += args[i];
        i++;
    }
    return name;
}

std::string get_pwd(std::string args)
{
    std::string pwd;
    size_t i = 0;

    // Ignore la première partie (le nom) et trouve le mot de passe après le premier espace
    while (args[i] != ' ' && i < args.size())
        i++;
    i++;  // Ignore l'espace
    while (i < args.size())
    {
        pwd += args[i];
        i++;
    }
    return pwd;
}

bool OPER_command(t_serv *server, std::string const & args, int sender_fd)
{
    std::string name = get_name(args);
    std::string pwd = get_pwd(args);

    std::cout << "args = " << args << std::endl;  // Debugging output

    // Vérifie si les arguments sont suffisants
    if (args.empty() || args.size() < 2)
    {
        send_message(server, ERR_NEEDMOREPARAMS(int_to_str(sender_fd), "OPER"), sender_fd);
        return false;
    }

    // Vérifie si l'utilisateur est déjà enregistré
    if (server->client_map[sender_fd]->isRegistred() == true)
    {
        // Si le nom ou le mot de passe ne correspondent pas, renvoie une erreur
        if (name == server->client_map[sender_fd]->getNickname() || pwd != server->_Pwd)
        {
            send_message(server, ERR_PWDMISMATCH(int_to_str(sender_fd)), sender_fd);
            return false;
        }
        else
        {
            // Si tout est correct, l'utilisateur devient un opérateur
            server->client_map[sender_fd]->set_isOperator(true);
            send_message(server, RPL_YOUREOPER(server->client_map[sender_fd]->getNickname()), sender_fd);
            server->operator_fds.push_back(sender_fd);  // Ajoute l'utilisateur à la liste des opérateurs
            return true;
        }
    }
    return false;
}
