/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Join.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/06 10:22:59 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../../include/Server.hpp"
#include "../../include/Command.hpp"
#include "../../include/Reply.hpp"

/**
 * Extrait le nom du canal à partir des arguments de la commande.
 * 
 * @param args - Les arguments de la commande JOIN.
 * @return Le nom du canal extrait des arguments.
 */
std::string get_channel_name(std::string const & args)
{
    std::string channel_name;
	
    // Parcourt les caractères de args jusqu'à rencontrer un espace.
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == ' ')  // Arrête la boucle dès qu'un espace est trouvé.
            break;
        channel_name += args[i];  // Ajoute les caractères au nom du canal.
    }

    return (channel_name);  // Retourne le nom du canal extrait.
}

/**
 * Extrait la clé du canal (si elle existe) à partir des arguments de la commande.
 * 
 * @param args - Les arguments de la commande JOIN.
 * @return La clé du canal (ou une chaîne vide si aucune clé n'est fournie).
 */
std::string get_key(std::string const & args)
{
    std::string key = "";
	
    // Parcourt les caractères de args.
    for (size_t i = 0; i < args.size(); i++) {
        if (args[i] == ' ') {  // Si un espace est trouvé, le reste est la clé.
            key = args.substr(i + 1);  // Extrait la clé à partir du caractère suivant l'espace.
            break;
        }
    }

    return (key);  // Retourne la clé extraite.
}

/**
 * Envoie un message contenant la liste des utilisateurs d'un canal.
 * 
 * @param server - Le serveur contenant les informations sur les clients et les canaux.
 * @param channel_name - Le nom du canal dont on veut lister les utilisateurs.
 * @param sender_fd - Le descripteur de fichier du client qui demande la liste.
 */
void print_names(t_serv *server, std::string const & channel_name, int sender_fd)
{
    Client* target_client = server->client_map[sender_fd];  // Récupère le client qui demande la liste des noms.
    Channel* myChannel = getChannel(channel_name, server);  // Récupère le canal à partir du nom.

    if (myChannel == NULL)  // Si le canal n'existe pas, on arrête la fonction.
        return;

    std::string clients_info = "";  // Chaîne pour contenir les informations sur les clients.

    const std::vector<int>& client_fds = myChannel->getclient();  // Récupère la liste des fds des clients du canal.

    // Parcourt les descripteurs de fichiers des clients du canal.
    for (size_t i = 0; i < client_fds.size(); ++i)
	{
        int client_fd = client_fds[i];

        // Si le fd est invalide, on arrête.
        if (client_fd <= 0 || client_fd > MAX_EVENTS)
            break;

        Client* client = server->client_map[client_fd];  // Récupère le client à partir de son fd.

        // Si le client est opérateur, on ajoute un "@" devant son surnom.
        if (myChannel->is_operator(client_fd) || client->isOperator())
            clients_info += "@";

        clients_info += client->getNickname();  // Ajoute le surnom du client à la chaîne.

        // Ajoute un espace entre les surnoms sauf pour le dernier client.
        if (i < client_fds.size() - 1)
            clients_info += " ";
    }

    // Envoie un message au client avec la liste des utilisateurs du canal.
    send_message(server, RPL_NAMREPLY(channel_name, target_client->getNickname(), target_client->getClientrname(), "127.0.0.1", clients_info), sender_fd);
    send_message(server, RPL_ENDOFNAMES(channel_name, target_client->getNickname(), target_client->getClientrname(), "127.0.0.1"), sender_fd);
}

/**
 * Traite la commande JOIN pour qu'un client rejoigne un canal.
 * 
 * @param server - Le serveur où la commande est traitée.
 * @param args - Les arguments de la commande JOIN, contenant le nom du canal et la clé.
 * @param sender_fd - Le descripteur de fichier du client qui envoie la commande.
 * @return true si le client a rejoint le canal avec succès, false sinon.
 */
bool JOIN_command(t_serv *server, std::string const & args, int sender_fd)
{
    if (args.empty())  // Si les arguments sont vides, renvoie une erreur.
	{
        send_message(server, ERR_NEEDMOREPARAMS(int_to_str(sender_fd), "JOIN"), sender_fd);
        return (false);
    }

    std::string channel_name = get_channel_name(args);  // Récupère le nom du canal.
    channel_name.erase(std::remove(channel_name.begin(), channel_name.end(), ' '), channel_name.end());  // Supprime les espaces.
    std::string key = get_key(args);  // Récupère la clé (si fournie).

    Channel *myChannel = NULL;

    // Vérifie si le nom du canal commence par "#", sinon renvoie une erreur.
    if (args[0] != '#')
	{
        send_message(server, ERR_BADCHANMASK(channel_name), sender_fd);
        return (false);
    }
    else
	{
        // Vérifie si le canal existe déjà.
        std::map<std::string, Channel*>::iterator it = server->channels.find(channel_name);
        if (it != server->channels.end())
		{
            myChannel = it->second;

            // Vérifie les conditions d'entrée dans le canal (privé, limite de clients, clé).
            if (myChannel->isInviteOnly() == true && myChannel->is_invited(sender_fd) == false)
			{
                send_message(server, ERR_INVITEONLYCHAN(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
                return (false);
            }
            if (myChannel->hasclientLimit() == true && myChannel->getNbclients() >= myChannel->getMaxclientnb())
            {
                send_message(server, ERR_CHANNELISFULL(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
                return (false);
            }
            if (myChannel->getChannelPwd() != key)
			{
                send_message(server, ERR_BADCHANNELKEY(server->client_map[sender_fd]->getNickname(), channel_name), sender_fd);
                return (false);
            }
            if (myChannel->is_client(sender_fd))  // Si le client est déjà dans le canal, il n'a rien à faire.
                return (true);

            myChannel->addClient(sender_fd);  // Ajoute le client au canal.
            myChannel->incrementLimit();  // Incrémente le nombre de clients du canal.
        }
        else {
            // Si le canal n'existe pas, crée un nouveau canal.
            Channel *new_channel = new Channel(channel_name, sender_fd);
            if (!key.empty()) {
                new_channel->setChannelPwd(key);  // Assigne la clé au canal si elle est fournie.
                new_channel->setChannelHasPwd(true);  // Indique que le canal a une clé.
            }
            send_message(server, CREATEDCHANNEL(channel_name), sender_fd);  // Message pour informer que le canal a été créé.
            server->channels[channel_name] = new_channel;
            myChannel = new_channel;
            myChannel->addClient(sender_fd);  // Ajoute le client au canal.
            myChannel->incrementLimit();  // Incrémente le nombre de clients du canal.
        }
    }

    // Envoie un message de diffusion à tous les clients du canal, indiquant que le client a rejoint.
    myChannel->broadcast(JOIN(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "127.0.0.1", channel_name), -1);

    // Si le canal a un sujet, envoie le sujet au client qui vient de rejoindre.
    if (myChannel->isTopicSet() == true)
        send_message(server, RPL_TOPIC(server->client_map[sender_fd]->getNickname(), server->client_map[sender_fd]->getClientrname(), "127.0.0.1", channel_name, myChannel->getTopic()), sender_fd);

    // Envoie la liste des clients présents dans le canal.
    print_names(server, channel_name, sender_fd);
    
    return true;
}
