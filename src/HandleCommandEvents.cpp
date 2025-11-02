/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HandleCommandEvents.cpp                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/04 17:41:43 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../include/Server.hpp"
#include "../include/Command.hpp"
#include "../include/Reply.hpp"

// Envoie un message à un client en s'assurant qu'il respecte la limite de 510 caractères imposée par le protocole IRC
bool send_message(t_serv *server, std::string const &message, int sender_fd)
{
    (void) server; // Paramètre inutilisé

    std::string tmp = message;
    
    // Tronque le message à 510 caractères max et ajoute un retour à la ligne
    if (tmp.size() > 510)
        tmp = tmp.substr(0, 510) + "\r\n";

    // Envoie le message au client via send()
    send(sender_fd, tmp.c_str(), tmp.size(), 0);
    
    // Affiche le message envoyé dans la console pour le debug
    std::cout << MAGENTA << "message sent: " << tmp << RESET << std::endl;

    return true;
}

// Exécute une liste de commandes envoyées par un client
void execute_commands(t_serv *server, std::vector<std::pair<std::string, std::string> > commands, int sender_fd)
{
    print_commandsargs(commands); // Affiche les commandes pour le debug

    for (size_t i = 0; i < commands.size(); i++)
    {
        std::pair<std::string, std::string> command_pair = commands[i];
        std::cout << "Command[" << i << "].first = " << command_pair.first << std::endl;
        std::cout << "Command[" << i << "].second = " << command_pair.second << std::endl;

        // Vérifie quelle commande a été envoyée et appelle la fonction correspondante
        if (commands[i].first == "PASS")
        {
            if (PASS_command(server, commands[i].second, sender_fd) == false)
            {
                client_disconnection(server, sender_fd);
                break;
            }
        }
        else if (commands[i].first == "NICK")
        {
            if (check_pwd(server, sender_fd) == false)
            {
                client_disconnection(server, sender_fd);
                break;
            }
            NICK_command(server, commands[i].second, sender_fd);
        }
        else if (commands[i].first == "USER")
            USER_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "PING")
            PING_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "OPER")
            OPER_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "QUIT")
            QUIT_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "JOIN")
            JOIN_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "PRIVMSG")
            PRIVMSG_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "KICK")
            KICK_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "PART")
            PART_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "TOPIC")
            TOPIC_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "INVITE")
            INVITE_command(server, commands[i].second, sender_fd);
        else if (commands[i].first == "MODE")
            MODE_command(server, commands[i].second, sender_fd);
        else
            UNKNOWN_command(server, commands[i].first, sender_fd); // Gère une commande inconnue
    }
}


// Reçoit des données d'un client et les traite en exécutant les commandes reçues
void receive_byts(t_serv *server, int i)
{
    int sender_fd = server->epoll.events[i].data.fd;
    char buffer[BUFFER_SIZE];

    // Réception des données du client
    int read_bytes = recv(sender_fd, buffer, BUFFER_SIZE, 0);
    
    // Si le client s'est déconnecté ou s'il y a une erreur, on le supprime
    if (read_bytes <= 0)
    {
        client_disconnection(server, sender_fd);
    }
    else
    {
        std::string new_data(buffer, read_bytes);

        // Ajout des nouvelles données reçues à celles déjà en attente pour ce client
        server->client_map[sender_fd]->append_partial_data(new_data);

        size_t pos;
        // Recherche d'une commande complète (terminée par "\r\n")
        while ((pos = server->client_map[sender_fd]->getPartialData().find("\r\n")) != std::string::npos)
        {
            // Extraction de la commande complète
            std::string command = server->client_map[sender_fd]->getPartialData().substr(0, pos + 2);

            // Découpe de la commande en son nom et ses arguments
            std::vector<std::pair<std::string, std::string> > commands = server->client_map[sender_fd]->splitBuffer(command);

            // Exécution des commandes reçues
            execute_commands(server, commands, sender_fd);

            try
            {
                // Mise à jour des données partielles restantes après traitement de la commande
                Client *client = server->client_map.at(sender_fd);
                client->setPartialdata(client->getPartialData().substr(pos + 2));
            }
            catch (const std::out_of_range &oor)
            {
                // Gestion d'erreur si le client n'existe plus
                std::cerr << BOLDRED << "Inexistant client with fd: " << sender_fd << RESET << std::endl;
                break;
            }
        }
    }
}
