/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Invite.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/06 09:53:05 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

Channel* getChannel(std::string const & channel_name, t_serv *server) {
    // Recherche le canal dans la carte des canaux du serveur.
    std::map<std::string, Channel*>::iterator it = server->channels.find(channel_name);

    // Si le canal est trouvé, retourne son pointeur, sinon retourne NULL.
    if (it != server->channels.end())
        return it->second;
    else
        return (NULL);
}

/**
 * Recherche un client par son surnom dans le serveur.
 * @param nick - Le surnom du client à rechercher.
 * @param server - Le serveur où chercher le client.
 * @return Pointeur vers le client si trouvé, sinon NULL.
 */
Client* getClientFromIrssi(std::string const & nick, t_serv* server) {
    Client* myClient = NULL;

    // Parcourt la carte des clients du serveur.
    for (std::map<int, Client*>::iterator it = server->client_map.begin(); it != server->client_map.end(); ++it)
	{
        myClient = it->second;

        // Si le surnom du client correspond, retourne le client trouvé.
        if (nick == myClient->getNickname())
		{
            return myClient;
        }
    }

    // Si le client n'est pas trouvé, retourne NULL.
    return (NULL);
}

/**
 * Traite la commande INVITE pour inviter un client dans un canal.
 * 
 * @param server - Le serveur où l'invitation est effectuée.
 * @param args - Les arguments de la commande, contenant le surnom du client et le nom du canal.
 * @param sender_fd - Le descripteur de fichier du client qui envoie l'invitation.
 * @return true si la commande a été traitée avec succès, false sinon.
 */
bool INVITE_command(t_serv *server, std::string const & args, int sender_fd)
{
    std::string nickname = get_channel_name(args);  // Récupère le surnom du client à inviter.
    std::string channel_name = get_key(args);  // Récupère le nom du canal.

    // Vérifie si les arguments sont valides.
    if (args.empty() || nickname.empty() || channel_name.empty())
	{
        send_message(server, ERR_NEEDMOREPARAMS(server->client_map[sender_fd]->getNickname(), "INVITE"), sender_fd);
   		return (false);
    }

    // Vérifie si le nom du canal est valide (doit commencer par '#').
    if (channel_name[0] != '#')
	{
		send_message(server, ERR_BADCHANMASK(channel_name), sender_fd);
        return (false);
	}

    // Vérifie si le canal existe.
    if (server->channels.find(channel_name) == server->channels.end())
	{
		send_message(server, ERR_NOSUCHCHANNEL(channel_name, channel_name), sender_fd);
		return (false);
	}

    // Récupère le canal à partir du nom.
    Channel* myChannel = getChannel(channel_name, server);
	
    // Si le canal n'existe pas, renvoie une erreur.
    if (myChannel == NULL)
	{
        send_message(server, ERR_NOSUCHCHANNEL(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
        return (false);
    }

    // Vérifie si le client qui envoie l'invitation est dans le canal.
    if (myChannel->is_client(sender_fd) == false)
	{
		send_message(server, ERR_NOTONCHANNEL(channel_name, nickname), sender_fd);
		return (false);
	}

    // Récupère le client cible (celui qui est invité).
    Client* target_client = getClientFromIrssi(nickname, server);

    // Si le client cible n'existe pas, renvoie une erreur.
    if (target_client == NULL)
	{
        send_message(server, ERR_NOSUCHNICKCHANNEL(nickname), sender_fd);
        return (false);
    }

    // Vérifie si le canal est privé et si l'utilisateur a les droits pour inviter.
    if (myChannel->isInviteOnly() == true && (myChannel->is_operator(sender_fd) == false && server->client_map[sender_fd]->isOperator() == false))
	{
        send_message(server, ERR_CHANOPRIVSNEEDED(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
        return (false);
    }

    // Vérifie si le client cible est déjà invité.
    if (myChannel->is_invited(target_client->get_fd()))
	{
        send_message(server, ERR_CLIENTONCHANNEL(server->client_map[sender_fd]->getNickname(), nickname, channel_name), sender_fd);
        return (false);
    }

    // Envoie un message de confirmation à l'utilisateur qui a invité.
    send_message(server, RPL_INVITING(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), server->client_map[sender_fd]->getNickname(), target_client->getNickname(), channel_name), sender_fd);

    // Invite le client cible à rejoindre le canal.
    myChannel->inviteClient(target_client->get_fd());
    myChannel->inviteClient(sender_fd);  // Le client qui invite est également inscrit.

    // Envoie un message de diffusion à tous les utilisateurs du canal.
    myChannel->broadcast(INVITE(client_id(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "localhost"), target_client->getNickname(), channel_name), target_client->get_fd());

    // Envoie un message privé à l'utilisateur cible l'informant de l'invitation.
    std::string invite_msg = "You have been invited to join " + channel_name + " by " + server->client_map[sender_fd]->getNickname();
    std::string sender_name;

    for (std::map<int, Client*>::iterator it = server->client_map.begin(); it != server->client_map.end(); it++)
    {
        if (server->client_map[it->first]->get_fd() == sender_fd)
            sender_name = server->client_map[it->first]->getNickname();    
    }

    std::string  comment = target_client->getNickname() + " : "  + invite_msg;

    // Envoie un message privé au client cible.
    PRIVMSG_command(server, comment, target_client->get_fd());

    return (true);
}
