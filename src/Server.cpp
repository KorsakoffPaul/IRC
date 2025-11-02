/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/04 16:43:04 by uboudigu          #+#    #+#             */
/*   Updated: 2025/01/01 00:08:53 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../include/Server.hpp"
#include <iostream>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>


// Variable globale utilisée pour gérer l'état du serveur.
// Elle est modifiée par le gestionnaire de signal pour permettre un arrêt propre.
bool Open = true;

/*
 * Gestionnaire de signal pour capturer SIGINT (Ctrl + C).
 * Lorsque SIGINT est reçu, il met `Open` à `false`, ce qui
 * permet de sortir proprement de la boucle principale du serveur.
 */
void signal_handler(int sig)
{
	if (sig == SIGINT)
	{
		Open = false;
	}
}

/*
 * Fonction principale du serveur IRC.
 * Elle initialise le serveur, configure le gestionnaire de signal
 * et lance la gestion des clients.
 */
void coreIRC(t_serv *server)
{
	std::cout << BOLDGREEN << "Port is: " << server->_port << std::endl;
	std::cout << "Password is: " << server->_Pwd << RESET << std::endl;
	
	struct sigaction sa = {};
	std::cout << YELLOW << "Initializing server..." << RESET << std::endl;

	// Initialise le serveur et gère les erreurs en cas d'échec.
	if (!initServer(server))
		clear_data(server);

	// Configure le gestionnaire de signal pour capturer SIGINT.
	sa.sa_handler = signal_handler;
	sa.sa_flags = SA_RESTART;  // Relance les appels système interrompus
	sigemptyset(&sa.sa_mask);  // Réinitialise le masque de signaux
	if (sigaction(SIGINT, &sa, NULL))
		clear_data(server);

	std::cout << YELLOW << "Initializing client..." << RESET << std::endl;
	initClients(server);
}

/*
 * Initialise le socket du serveur et le configure pour écouter les connexions entrantes.
 * @param server - Structure contenant les données du serveur.
 * @return true si l'initialisation est réussie, sinon false.
 */
bool initServer(t_serv *server)
{
	server->opt = 1;

	// Création du socket serveur (IPv4, TCP)
	server->server_fd  = socket(AF_INET, SOCK_STREAM, 0);
	if (server->server_fd < 0)
		return (false);

	// Permet la réutilisation de l'adresse et du port (utile pour éviter les erreurs lors d'un redémarrage rapide du serveur)
	if (setsockopt(server->server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &server->opt, sizeof(server->opt)) < 0)
		return (false);
	
	// Configuration de l'adresse et du port du serveur
	server->serv_addr = sockaddr_in();
	server->serv_addr.sin_family = AF_INET;  // IPv4
	server->serv_addr.sin_port = htons(server->_port);  // Convertit le port en format réseau
	server->serv_addr.sin_addr.s_addr = htonl(INADDR_ANY);  // Accepte les connexions de toutes les interfaces réseau

	// Associe le socket à l'adresse et au port définis
	if (bind(server->server_fd, (struct sockaddr *)&server->serv_addr, sizeof(server->serv_addr)) < 0)
		return (false);
	
	server->size = sizeof(server->serv_addr);

	// Met le socket en mode écoute pour accepter les connexions entrantes
	if (listen(server->server_fd, MAX_EVENTS) < 0)
		return (false);
	
	return (true);
}
