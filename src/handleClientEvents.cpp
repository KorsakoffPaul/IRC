/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   handleClientEvents.cpp                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/04 17:15:41 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../include/Server.hpp"
#include "../include/Reply.hpp"

// Initialise les clients et gère les événements en utilisant epoll
void initClients(t_serv *server)
{
    int nb_events = 0;
    
    // Création de l'instance epoll
    server->epoll.fd = epoll_create1(0);
    if (server->epoll.fd < 0)
        clear_data(server); // Nettoie les ressources en cas d'erreur
    
    // Configuration de epoll pour surveiller le socket principal du serveur
    server->epoll.event.events = EPOLLIN;
    server->epoll.event.data.fd = server->server_fd;
    
    if (epoll_ctl(server->epoll.fd, EPOLL_CTL_ADD, server->server_fd, &server->epoll.event) < 0)
    {
        clear_data(server); // Nettoie si l'ajout échoue
    }
    
    // Boucle principale de gestion des événements
    while (Open)
    {
        // Attente des événements clients
        nb_events = epoll_wait(server->epoll.fd, server->epoll.events, MAX_EVENTS, -1);
        if (nb_events < 0)
            clear_data(server); // Nettoie si epoll_wait échoue

        // Parcours des événements et gestion des clients concernés
        for (int i = 0; i < nb_events; i++)
            handleClientEvents(server, i);
    }
}

// Accepte une nouvelle connexion client et l'ajoute à la liste des clients gérés
void client_connection(t_serv *server)
{
    struct sockaddr_in socket_new_con = sockaddr_in();
    struct epoll_event event_new_con = epoll_event();
    socklen_t socket_new_con_len = sizeof(socket_new_con);

    // Accepte la connexion entrante
    server->new_fd = accept(server->server_fd, (struct sockaddr *)&socket_new_con, &socket_new_con_len);
    if (server->new_fd < 0)
        clear_data(server); // Nettoie en cas d'échec

    // Création d'un nouvel objet Client et stockage dans la map
    Client *new_client = new Client(server->new_fd);
    server->client_map.insert(std::pair<int, Client*>(server->new_fd, new_client));
    
    // Ajout du client à la liste des file descriptors ouverts
    server->open_fds.push_back(server->new_fd);
    
    // Configuration de epoll pour surveiller les événements du client
    event_new_con.events = EPOLLIN | EPOLLRDHUP; // EPOLLRDHUP pour détecter la fermeture distante
    event_new_con.data.fd = server->new_fd;
    
    if (epoll_ctl(server->epoll.fd, EPOLL_CTL_ADD, server->new_fd, &event_new_con) < 0)
        clear_data(server); // Nettoie en cas d'échec de l'ajout à epoll
}

// Gère la déconnexion d'un client et libère ses ressources
void client_disconnection(t_serv *server, int disc_fd)
{
    // Supprime le file descriptor de epoll
    epoll_ctl(server->epoll.fd, EPOLL_CTL_DEL, disc_fd, &server->epoll.event);
    
    if (disc_fd > -1)
        close(disc_fd); // Ferme le socket du client

    // Recherche du client dans la map
    t_client::iterator client_it = server->client_map.find(disc_fd);
    if (client_it != server->client_map.end())
    {
        close(disc_fd); // Assure que le socket est bien fermé

        // Suppression de l'objet Client
        if (client_it->second)
            delete client_it->second;

        server->client_map.erase(client_it); // Retire le client de la map
    }

    // Suppression du client de la liste des FDs ouverts
    std::vector<int>::iterator it = server->open_fds.begin();
    while (it != server->open_fds.end())
    {
        if (*it == disc_fd) {
            it = server->open_fds.erase(it); // Supprime l'entrée correspondante
            break;
        }
        else
            ++it;
    }
}

// Gère les événements des clients en fonction de leur état dans epoll
void handleClientEvents(t_serv *server, int i)
{
    const int client_fd = find_client_fd(server->epoll.events[i].data.fd, server);

    // Si l'événement concerne le socket principal, accepter une nouvelle connexion
    if (server->epoll.events[i].data.fd == server->server_fd)
        client_connection(server);

    // Vérifie si l'événement est une erreur ou une fermeture de connexion
    if ((server->epoll.events[i].events & EPOLLERR) || (server->epoll.events[i].events & EPOLLHUP)
        || (server->epoll.events[i].events & EPOLLRDHUP) || !(server->epoll.events[i].events & EPOLLIN))
    {
        client_disconnection(server, server->epoll.events[i].data.fd);
    }
    else if (client_fd != -1) // Si l'événement est valide et concerne un client existant
    {
        receive_byts(server, i); // Lire les données envoyées par le client
    }
}
