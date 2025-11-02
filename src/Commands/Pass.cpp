/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Pass.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/07 09:14:13 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

bool PASS_command(t_serv *server, std::string const &password, int sender_fd)
{
    // Vérifie si l'utilisateur est déjà enregistré (mot de passe déjà fourni)
    if (server->client_map[sender_fd]->hasPwd() == true)
    {
        // Si oui, envoie un message d'erreur indiquant que l'utilisateur est déjà enregistré
        send_message(server, ERR_ALREADYREGISTERED(int_to_str(sender_fd)), sender_fd);
        return false;
    }
    // Vérifie si le mot de passe n'est pas spécifié (vide)
    else if (password.size() == 0)
    {
        // Si oui, envoie un message d'erreur indiquant qu'il manque des paramètres
        send_message(server, ERR_NEEDMOREPARAMS(int_to_str(sender_fd), "PASS"), sender_fd);
        return false;
    }
    // Vérifie si le mot de passe correspond au mot de passe du serveur
    else if (password == server->_Pwd)
    {
        // Si le mot de passe est correct, marque l'utilisateur comme ayant un mot de passe valide
        server->client_map[sender_fd]->set_hasPwd(true);
    }
    // Si le mot de passe ne correspond pas
    else if (password != server->_Pwd)
    {
        // Envoie un message d'erreur pour indiquer une mauvaise correspondance de mot de passe
        send_message(server, ERR_PWDMISMATCH(int_to_str(sender_fd)), sender_fd);
        return false;
    }
    return true;
}
