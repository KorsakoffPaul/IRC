/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Topic.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/07 09:31:34 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

std::string get_topic(std::string const & args)
{
	std::string topic = "";
	
	for (size_t i = 0; i < args.size(); i++)
	{
		if (args[i] == ' ')
		{
			topic = args.substr(i + 1);
			break;
		}
	}
	return (topic);
}
bool TOPIC_command(t_serv *server, std::string const & args, int sender_fd)
{
    // Vérification de la validité des arguments (doit être au moins de taille 2)
    if (args.size() < 2 || args.empty())
    {
        send_message(server, ERR_NEEDMOREPARAMS(int_to_str(sender_fd), "TOPIC"), sender_fd);
        return (false);
    }

    // Initialisation des variables
    Client* target_client = server->client_map[sender_fd];
    Channel* myChannel = NULL;
    std::string channel_name = get_channel_name(args);

    // Vérification si le nom du canal est valide (doit commencer par '#')
    if (channel_name[0] != '#')
    {
        send_message(server, ERR_BADCHANMASK(channel_name), sender_fd);
        return (false);
    }
    
    // Récupération du topic du canal
    std::string topic = get_topic(args);
    std::map<std::string, Channel*>::iterator it = server->channels.find(channel_name);
    
    // Vérification si le canal existe
    if (it != server->channels.end())
    {
        myChannel = it->second;

        // Vérification si l'utilisateur fait partie du canal
        if (!myChannel->is_client(sender_fd))
        {
            send_message(server, ERR_NOTONCHANNEL(channel_name, server->client_map[sender_fd]->getNickname()), sender_fd);
            return (false);
        }

        // Si aucun topic n'est spécifié dans la commande
        if (topic.empty())
        {
            // Si un topic est déjà défini pour le canal, on le retourne
            if (myChannel->isTopicSet())
                send_message(server, RPL_TOPIC(target_client->getNickname(), target_client->getClientrname(), "localhost", channel_name, myChannel->getTopic()), sender_fd);
            else
                send_message(server, RPL_NOTOPIC(target_client->getNickname(), target_client->getClientrname(), "localhost", channel_name), sender_fd);
            return (true);
        }
        else
        {
            // Si le topic est protégé, vérifier si l'utilisateur est un opérateur du canal
            if (myChannel->isTopicProtected() == true && myChannel->is_operator(sender_fd) == false)
            {
                send_message(server, ERR_CHANOPRIVSNEEDED(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
                return (false);
            }
            
            // Si le topic est vide ou trop court, on le supprime
            if (topic.size() <= 1)
            {
                myChannel->unsetTopic();
                myChannel->broadcast(RPL_TOPIC2(target_client->getNickname(), target_client->getClientrname(), "localhost", channel_name, topic), -1);
            }
            else
            {
                // Sinon, on définit un nouveau topic
                myChannel->setTopic(topic);
                myChannel->broadcast(RPL_TOPIC2(target_client->getNickname(), target_client->getClientrname(), "localhost", channel_name, topic), -1);
            }
            return (true);
        }
    }
    else
    {
        // Si le canal n'existe pas
        send_message(server, ERR_NOSUCHCHANNEL(target_client->getNickname(), channel_name), sender_fd);
        return (false);
    }
    return (true);
}
