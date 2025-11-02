/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Part.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/07 09:06:50 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

std::string get_reason(std::string const & args)
{
    std::string reason;
    
    // Recherche du caractère ':' dans les arguments
    for (size_t i = 0; i < args.size(); i++)
    {
        if (args[i] == ':')
        {
            reason = args.substr(i + 1); // Extrait la sous-chaîne après le ':'
            break;
        }
    }
    return reason;
}

bool PART_command(t_serv *server, std::string const & args, int sender_fd)
{
    // Vérifie si les arguments sont présents
    if (args.empty())
    {
        send_message(server, ERR_NEEDMOREPARAMS(int_to_str(sender_fd), "PART"), sender_fd);
        return false;
    }
    
    // Récupère le nom du canal et la raison du départ
    std::string channel_name = get_channel_name(args);
    std::string reason = get_reason(args);
    
    // Vérifie si le nom du canal est valide (doit commencer par '#')
    if (channel_name[0] != '#')
    {
        send_message(server, ERR_BADCHANMASK(channel_name), sender_fd);
        return false;
    }
    
    // Supprime les espaces éventuels du nom du canal
    channel_name.erase(std::remove(channel_name.begin(), channel_name.end(), ' '), channel_name.end());
    
    // Recherche du canal dans la liste des canaux du serveur
    std::map<std::string, Channel*>::iterator it = server->channels.find(channel_name);
    
    // Si le canal existe
    if (it != server->channels.end())
    {
        Channel *myChannel = it->second;
        
        // Vérifie si l'utilisateur est membre du canal
        if (!myChannel->is_client(sender_fd))
        {
            send_message(server, ERR_NOTONCHANNEL(channel_name, server->client_map[sender_fd]->getNickname()), sender_fd);
            return false;
        }
        
        // Diffuse le message de départ (avec ou sans raison)
        if (reason.empty())
        {
            myChannel->broadcast(PART_WOREASON(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "127.0.0.1", channel_name), -1);
        }
        else
        {
            myChannel->broadcast(PART_WREASON(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "127.0.0.1", channel_name, reason), -1);
        }
        
        // L'utilisateur quitte le canal
        myChannel->part(sender_fd);
        
        // Si le canal n'a plus de membres, il est supprimé
        if (myChannel->getclient().empty())
        {
            delete myChannel;
            server->channels.erase(it);
        }
        return true;
    }
    else
    {
        // Si le canal n'existe pas, envoie une erreur
        send_message(server, ERR_NOSUCHCHANNEL(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
        return false;
    }
    return true;
}
