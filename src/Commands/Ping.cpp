/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Ping.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/07 09:17:22 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

bool PING_command(t_serv *server, std::string const &args, int sender_fd)
{
    // Si l'utilisateur n'est pas encore enregistré
    if (server->client_map[sender_fd]->isRegistred() == false)
    {
        // Si les arguments sont vides, envoie un message PING avec une réponse vide
        if (args.empty())
            send_message(server, PING(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), ""), sender_fd);
        else
            // Si les arguments sont présents, envoie un message PING avec les arguments fournis
            send_message(server, PING(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), args), sender_fd);
    }
    else
    {
        // Si l'utilisateur est enregistré, répond avec un message PONG
        if (args.empty())
            send_message(server, PONG(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), ""), sender_fd);
        else
            // Si les arguments sont présents, envoie un message PONG avec les arguments fournis
            send_message(server, PONG(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), args), sender_fd);
    }
    return true;
}
