/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Kick.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/06 14:58:24 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

std::string get_comment(std::string const & args)
{
    std::string comment;
    
    // Parcourt les caractères de args.
    for (size_t i = 0; i < args.size(); i++)
    {
        if (args[i] == ':')  // Si un ":" est trouvé, commence à extraire le commentaire.
        {
            comment = args.substr(i + 1);  // Récupère tout ce qui suit ":".
            break ;
        }
    }
    return (comment);  // Retourne le commentaire extrait.
}

std::string get_nickname(std::string const & args)
{
    std::string nickname;
    size_t i = 0;

    // Parcourt les caractères de args jusqu'au premier espace.
    while (i < args.size() && args[i] != ' ')
        i++;
    i++;  // Ignore l'espace après le premier mot (nom du canal).

    // Récupère le surnom du client.
    while (i < args.size() && args[i] != ' ')
    {
        nickname += args[i];
        i++;
    }
    return (nickname);  // Retourne le surnom extrait.
}

/**
 * Récupère le client correspondant à un surnom donné dans un canal spécifique.
 * 
 * @param channel_name - Le nom du canal où chercher le client.
 * @param nick - Le surnom du client.
 * @param server - Le serveur contenant les informations sur les clients et les canaux.
 * @return Le client correspondant ou NULL si aucun client avec ce surnom n'est trouvé.
 */
Client* getClient(std::string channel_name, std::string nick, t_serv *server)
{
    Client* myclient;
    
    // Récupère les descripteurs de fichier des clients dans le canal.
    std::vector<int> client_fds = server->channels[channel_name]->getclient();

    // Parcourt la liste des clients dans le canal.
    for (std::vector<int>::iterator it = client_fds.begin(); it != client_fds.end(); ++it)
    {
        int client_fd = *it;
        myclient = server->client_map.at(client_fd);  // Récupère le client à partir de son descripteur de fichier.

        if (nick == myclient->getNickname())  // Vérifie si le surnom correspond à celui du client.
            return (myclient);  // Retourne le client si trouvé.
    }
    return (NULL);  // Retourne NULL si aucun client avec le surnom donné n'a été trouvé.
}
/**
 * Traite la commande KICK pour expulser un client d'un canal.
 * 
 * @param server - Le serveur où la commande est traitée.
 * @param args - Les arguments de la commande KICK.
 * @param sender_fd - Le descripteur de fichier du client qui envoie la commande.
 * @return true si le client a été expulsé avec succès, false sinon.
 */
bool KICK_command(t_serv *server, std::string const & args, int sender_fd)
{
    // Récupère le nom du canal et le surnom de l'utilisateur à expulser.
    std::string channel_name = get_channel_name(args);
    std::string nickname = get_nickname(args);
	// Vérifie si le nom du canal est valide.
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
	std::string comment = get_comment(args);  // Récupère le commentaire (si fourni).
	Client* target_client = getClient(channel_name, nickname, server);  // Récupère le client à expulser.

	// Si le client n'est pas trouvé, envoie un message d'erreur.
	if (target_client == NULL)
	{
		send_message(server, ERR_NOSUCHNICKCHANNEL(nickname), sender_fd);
		return (false);
	}
	// Vérifie que le canal et le surnom sont valides.
	if (channel_name.empty() || nickname.empty())
	{
		send_message(server, ERR_NEEDMOREPARAMS(int_to_str(sender_fd), "KICK"), sender_fd);
		return (false);
	}
	// Vérifie que l'expulseur n'essaie pas de se kicker lui-même.
	if (server->client_map[sender_fd]->getNickname() == nickname)
	{
		send_message(server, "Cannot kick ourself\r\n", sender_fd);
		return (false);
	}
	// Vérifie que le client est bien dans le canal.
	if (server->channels[channel_name]->getChannelname() != channel_name)
	{
		send_message(server, ERR_NOSUCHCHANNEL(target_client->getNickname(), channel_name), sender_fd);
		return (false);
	}
	// Vérifie si le client à expulser est bien dans le canal.
	if (server->channels[channel_name]->is_client(target_client->get_fd()) == false)
	{
		send_message(server, ERR_NOTONCHANNEL(channel_name, target_client->getNickname()), sender_fd);
		return (false);
	}
	// Vérifie si l'expulseur est un opérateur du canal ou un opérateur global.
	if (server->channels[channel_name]->is_operator(sender_fd) == false && server->client_map[sender_fd]->isOperator() == false)
	{
		send_message(server, ERR_CHANOPRIVSNEEDED(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
		return (false);
	}
	// Vérifie si le client à expulser est dans le canal.
	if (server->channels[channel_name]->is_client(sender_fd) == false)
	{
		send_message(server, ERR_CLIENTNOTINCHANNEL(nickname, channel_name), sender_fd);
		return (false);
	}
	// Envoie un message de broadcast à tous les clients du canal indiquant que l'utilisateur a été expulsé.
	if (comment != "")
	{
		server->channels[channel_name]->broadcast(":" + target_client->getNickname() + "!" + server->client_map[sender_fd]->getNickname() + "localhost" + " KICK " + channel_name + " " + nickname + "\r\n", sender_fd);
	}
	else
	{
		server->channels[channel_name]->broadcast(":" + target_client->getNickname() + " KICK " + channel_name + " " + nickname + " :" + comment + "\r\n", sender_fd);
	}
	// Expulse le client du canal.
	server->channels[channel_name]->kickClient(target_client->get_fd());
		
	return (true);
}
