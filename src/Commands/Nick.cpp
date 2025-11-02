/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Nick.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/07 08:41:44 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

bool check_pwd(t_serv *server, int sender_fd)
{
    // Vérifie si l'utilisateur n'a pas encore défini de mot de passe
    if (!server->client_map[sender_fd]->hasPwd()) {
        // Si aucun mot de passe n'est défini, renvoie un message d'erreur
        send_message(server, ERR_NEEDMOREPARAMS(int_to_str(sender_fd), "PASS"), sender_fd);
        return (false);  // Retourne false pour indiquer que le mot de passe est manquant
    }
    return (true);  // Retourne true si le mot de passe est défini
}

bool NICK_command(t_serv *server, std::string nickname, int sender_fd)
{
    // Vérifie si le surnom (nickname) est vide
    if (nickname.empty())
    {
        // Envoie un message d'erreur si aucun surnom n'est donné
        if (server->client_map[sender_fd]->hasNickname())
            send_message(server, ERR_NONICKNAMEGIVEN(server->client_map[sender_fd]->getNickname()), sender_fd);
        else
            send_message(server, ERR_NONICKNAMEGIVEN(int_to_str(sender_fd)), sender_fd);
        return (false);  // Retourne false car le surnom est obligatoire
    }

    // Vérifie si le premier caractère du surnom est valide
    char firstChar = nickname[0];
    if (!(isalpha(firstChar) || firstChar == '[' || firstChar == ']' || firstChar == '{' || firstChar == '}' || firstChar == '\\' || firstChar == '|'))
    {
        // Envoie un message d'erreur si le surnom commence par un caractère invalide
        if (server->client_map[sender_fd]->hasNickname())
            send_message(server, ERR_ERRONEUSNICKNAME(int_to_str(sender_fd), nickname), sender_fd);
        else
            send_message(server, ERR_ERRONEUSNICKNAME(int_to_str(sender_fd), nickname), sender_fd);
        return (false);  // Retourne false car le surnom est invalide
    }
    
    // Vérifie si le surnom est déjà pris par un autre utilisateur
    for (size_t i = 0; i < server->open_fds.size(); i++)
    {
        if (server->client_map[server->open_fds[i]]->getNickname() == nickname)
        {
            // Si le surnom est pris, on ajoute un underscore à la fin pour éviter la collision
            if (server->client_map[sender_fd]->hasNickname() == true)
            {
                send_message(server, ERR_NICKNAMEINUSE(int_to_str(sender_fd), nickname), sender_fd);
                return (false);  // Retourne false car le surnom est déjà utilisé
            }
            nickname = nickname + "_";  // Modifie le surnom en ajoutant un "_"
            break;
        }
    }

    // Si le client a déjà un surnom, vérifie si l'utilisateur est enregistré
    if (server->client_map[sender_fd]->hasNickname() == true)
    {
        for (size_t i = 0; i <= server->open_fds.size(); i++)
        {
            if (server->client_map[server->open_fds[i]]->isRegistred() == true)
            {
                send_message(server, NICK(server->client_map[sender_fd]->getNickname(), "client", LOCAL_HOST, nickname), sender_fd);
                server->client_map[sender_fd]->setNickname(nickname);
                return (true);  // Retourne true après avoir défini le surnom
            }
        }
    }

    // Définit le surnom pour l'utilisateur et met à jour son état
    server->client_map[sender_fd]->setNickname(nickname);
    server->client_map[sender_fd]->set_hasNickname(true);

    // Si le client a déjà un nom de client et un mot de passe, mais n'est pas encore enregistré
    if (server->client_map[sender_fd]->hasclientname() == true && server->client_map[sender_fd]->hasPwd() == true && server->client_map[sender_fd]->isRegistred() == false)
    {
        server->client_map[sender_fd]->set_isRegistred(true);
        // Envoie un message de bienvenue une fois enregistré
        send_message(server, RPL_WELCOME(nickname, server->client_map[sender_fd]->getClientrname(), int_to_str(server->_port), LOCAL_HOST), sender_fd);
    }
    return (true);  // Retourne true après avoir défini le surnom et (éventuellement) enregistré l'utilisateur
}
