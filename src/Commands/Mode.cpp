/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Mode.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/06 15:41:21 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

std::string get_mode(std::string const & args)
{
    std::string mode = "";
    size_t i = 0;

    // Parcourt les caractères de args jusqu'à trouver un espace.
    while (i < args.size() && args[i] != ' ')
        i++;
    i++;  // Ignore l'espace après le nom du canal.

    // Récupère le mode.
    while (i < args.size() && args[i] != ' ')
    {
        mode += args[i];
        i++;
    }
    return (mode);  // Retourne le mode extrait.
}

std::string get_str(std::string const & args)
{
    std::string str = "";
    size_t i = 0;

    // Parcourt les arguments jusqu'à atteindre le premier espace.
    while (i < args.size() && args[i] != ' ')
        i++;
    i++;  // Ignore l'espace après le canal.

    // Ignore la partie de la commande liée au mode.
    while (i < args.size() && args[i] != ' ') {
        i++;
    }
    i++;  // Ignore l'espace après le mode.

    // Récupère le paramètre associé à l'option du mode.
    while (i < args.size() && args[i] != ' ') {
        str += args[i];
        i++;
    }
    return (str);  // Retourne la chaîne associée au mode (par exemple, un mot de passe de canal ou un surnom).
}
bool MODE_command(t_serv *server, std::string const & args, int sender_fd)
{
    std::string channel_name = get_channel_name(args);  // Récupère le nom du canal.
    std::string mode = get_mode(args);  // Récupère le mode (ex: +i, +k).
    std::string str = get_str(args);  // Récupère un argument supplémentaire pour le mode, si nécessaire.

    if (args.empty()) {
        send_message(server, ERR_NEEDMOREPARAMS(server->client_map[sender_fd]->getNickname(), "MODE"), sender_fd);
        return (false);
    }

    if (mode == "" || args[0] != '#') {
        return (true);
    }

    Channel* myChannel = getChannel(channel_name, server);  // Cherche le canal dans le serveur.

    if (myChannel == NULL) {
        send_message(server, ERR_NOSUCHCHANNEL(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
        return (false);
    }

    if (!myChannel->is_client(sender_fd)) {
        send_message(server, ERR_NOTONCHANNEL(channel_name, server->client_map[sender_fd]->getNickname()), sender_fd);
        return (false);
    }

    if (!myChannel->is_operator(sender_fd)) {
        send_message(server, ERR_NOPRIVILEGES(server->client_map[sender_fd]->getNickname()), sender_fd);
        return (false);
    }

    // Traitement pour les modes "+".
    if (mode[0] == '+') {
        if (mode[1] == 'i') {
            myChannel->setInviteOnly(true);
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "+i", "is now invite-only."), -1);
        }
        else if (mode[1] == 't') {
            myChannel->setProtectedTopic(true);
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "+t", "topic is now protected."), -1);
        }
        else if (mode[1] == 'k') {
            if (str == "") {
                send_message(server, ERR_NEEDMOREPARAMS(server->client_map[sender_fd]->getNickname(), "MODE"), sender_fd);
                return (false);
            }
            else if (myChannel->isChannelLocked()) {
                send_message(server, ERR_KEYSET(channel_name), sender_fd);
                return (false);
            }
            else {
                myChannel->setChannelHasPwd(true);
                myChannel->setChannelPwd(str);
                myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "+k", "is now locked."), -1);
            }
        }
        else if (mode[1] == 'o') {
            if (str == "") {
                send_message(server, ERR_NEEDMOREPARAMS(server->client_map[sender_fd]->getNickname(), "MODE"), sender_fd);
                return (false);
            }

            Client* client_operator = getClient(myChannel->getChannelname(), str, server);  // Récupère le client à promouvoir en opérateur.

            if (client_operator == NULL) {
                send_message(server, ERR_NOSUCHNICKCHANNEL(str), sender_fd);
                return (false);
            }
            else if (!myChannel->is_client(client_operator->get_fd())) {
                send_message(server, ERR_NOTONCHANNEL(myChannel->getChannelname(), str), sender_fd);
                return (false);
            }

            myChannel->add_operator_client(client_operator->get_fd());
            std::string comment = client_operator->getNickname() + " is now a channel operator";
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "+o", comment), -1);
            return (true);
        }
        else if (mode[1] == 'l') {
            if (str == "") {
                send_message(server, ERR_NEEDMOREPARAMS(server->client_map[sender_fd]->getNickname(), "MODE"), sender_fd);
                return (false);
            }
            int value = atoi(str.c_str());
            if (value < 1)
                return (false);
            myChannel->setMaxclientNb(value);
            myChannel->setHasclientLimit(true);
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "+l", "is now limited to " + str + " clients."), -1);
        }
        else {
            send_message(server, ERR_UNKNOWNMODE(mode), sender_fd);
            return (false);
        }
    }
    // Traitement pour les modes "-".
    else if (mode[0] == '-') {
        if (mode[1] == 'i') {
            myChannel->setInviteOnly(false);
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "-i", "is no longer invite-only."), -1);
        }
        else if (mode[1] == 't') {
            myChannel->setProtectedTopic(false);
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "-t", "topic is no longer protected."), -1);
        }
        else if (mode[1] == 'k') {
            myChannel->setChannelPwd("");
            myChannel->setChannelHasPwd(false);
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "-k", "is no longer locked."), -1);
        }
        else if (mode[1] == 'o') {
            if (str == "") {
                send_message(server, ERR_NEEDMOREPARAMS(server->client_map[sender_fd]->getNickname(), "MODE"), sender_fd);
                return (false);
            }

            Client* client_operator = getClient(myChannel->getChannelname(), str, server);  // Récupère le client à dégrader en non-opérateur.

            if (client_operator == NULL) {
                send_message(server, ERR_NOSUCHNICKCHANNEL(str), sender_fd);
                return (false);
            }
            else if (!myChannel->is_client(client_operator->get_fd())) {
                send_message(server, ERR_NOTONCHANNEL(myChannel->getChannelname(), str), sender_fd);
                return (false);
            }

            myChannel->del_operator_client(client_operator->get_fd());
            std::string comment = client_operator->getNickname() + " is not a channel operator anymore";
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "-o", comment), -1);
            return (true);
        }
        else if (mode[1] == 'l') {
            myChannel->setHasclientLimit(false);
            myChannel->broadcast(MODE2(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), channel_name, "-l", "is no longer limited in members."), -1);
        }
        else {
            send_message(server, ERR_UNKNOWNMODE(mode), sender_fd);
            return (false);
        }
    }
    else {
        send_message(server, ERR_UNKNOWNMODE(mode), sender_fd);
        return (false);
    }

    return (true);
}
