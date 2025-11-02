/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/04 17:00:35 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../include/Server.hpp"

/**
 * Nettoie toutes les ressources utilisées par le serveur.
 * Cette fonction ferme les descripteurs de fichiers, supprime les clients et les canaux,
 * et arrête la connexion du serveur avant de jeter une exception pour signaler l'arrêt.
 * 
 * @param server - Le serveur dont les ressources sont nettoyées.
 * @throws std::runtime_error - Lance une exception pour signaler que les données ont été nettoyées.
 */
void clear_data(t_serv *server)
{
	// Ferme et réinitialise le descripteur de fichier du serveur s'il est valide.
	if (server->server_fd > -1)
	{
		close(server->server_fd);
		server->server_fd = -1;
	}
	// Ferme et réinitialise le descripteur de fichier de la nouvelle connexion si valide.
	if (server->new_fd > -1)
	{
		close(server->new_fd);
		server->new_fd = -1;
	}
	// Ferme l'instance d'epoll si elle est valide.
	if (server->epoll.fd > -1)
		close(server->epoll.fd);
	// Ferme tous les descripteurs de fichier associés aux événements dans epoll.
	for (int i = 0; i < server->epoll.nb_events; ++i) {
		close(server->epoll.events[i].data.fd);
	}
	// Libère la mémoire allouée pour tous les clients.
	for (std::map<int, Client*>::iterator it = server->client_map.begin(); it != server->client_map.end(); ++it)
	{
			delete it->second;  // Supprime chaque client.
	}
	// Libère la mémoire allouée pour tous les canaux.
	for (t_channels::iterator it_channels = server->channels.begin(); it_channels != server->channels.end(); it_channels++)
		delete it_channels->second;  // Supprime chaque canal.

	// Effectue une fermeture complète du serveur.
	shutdown(server->server_fd, SHUT_RDWR);
	// Lève une exception pour signaler que les données ont été nettoyées et qu'il faut arrêter le serveur.
	throw std::runtime_error("Data Cleaned");
}

/**
 * Recherche le descripteur de fichier d'un client dans la carte des clients.
 * 
 * @param fd - Le descripteur de fichier à rechercher.
 * @param server - Le serveur dans lequel chercher le client.
 * @return Le descripteur de fichier du client trouvé, ou -1 si non trouvé.
 */
int find_client_fd(int fd, t_serv *server)
{
	// Parcourt la carte des clients et retourne le descripteur de fichier si trouvé.
	for (std::map<int, Client*>::iterator it = server->client_map.begin(); it != server->client_map.end(); ++it)
	{
		if (it->first == fd)
			return (it->first);  // Client trouvé, retourne son descripteur de fichier.
	}
	return (-1);  // Si le client n'a pas été trouvé, retourne -1.
}

/**
 * Récupère et affiche le nom d'hôte de la machine.
 */
void gethostname()
{
	char hostname[128];
	gethostname(hostname, 128);
	std::cout << PURPLE << "Hostname : " << hostname << RESET << std::endl;
}

std::string int_to_str(int n)
{
	std::stringstream ss;
	// Convertit l'entier en chaîne à l'aide d'un stringstream.
	ss << n;
	// Retourne la chaîne obtenue.
	return ss.str();
}
