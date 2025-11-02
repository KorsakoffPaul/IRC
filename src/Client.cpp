/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/12/10 17:12:05 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 17:16:19 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */



#include "../include/Client.hpp"

Client::Client(int fd): _clientname(""), _nickname(""), _messages(""), _partial_data(""),
		_fd(fd), _isOperator(false), _isRegistred(false), _hasNickname(false), _hasclientname(false),
		_hasPwd(false)
{
}

Client::~Client()
{
	if (this->_fd != -1)
		close(this->_fd);
}






std::string Client::getClientrname() const
{
	return (this->_clientname);
}

std::string Client::getRealname() const
{
	return (this->_realname);
}

std::string Client::getNickname() const
{
	return (this->_nickname);
}

std::string Client::getMessage() const
{
	return (this->_messages);
}

std::string Client::getPartialData() const
{
	return (this->_partial_data);
}

int Client::get_fd() const
{
	return (this->_fd);
}

bool    Client::isOperator() const
{
	return (this->_isOperator);
}

bool    Client::isRegistred() const
{
	return (this->_isRegistred);
}

bool    Client::hasNickname() const
{
	return (this->_hasNickname);
}

bool    Client::hasclientname() const
{
	return (this->_hasclientname);
}

bool    Client::hasPwd() const
{
	return (this->_hasPwd);
}

Channel*    Client::getChannels(std::string const & channel_name) const
{
	for (size_t i = 0; i < this->_channels.size(); ++i)
	{
		if (this->_channels[i]->getChannelname() == channel_name)
			return (this->_channels[i]);
	}
	return (NULL);
}





void    Client::setClientname(std::string const & clientname)
{
	this->_clientname = clientname;
}

void    Client::setRealName(std::string const & realname)
{
	this->_realname = realname;
}

void	Client::setNickname(std::string const & nickname)
{
	this->_nickname = nickname;
}

void	Client::setMessages(std::string const & message)
{
	this->_messages = message;
}

void	Client::append_partial_data(std::string const & data)
{
	std::cout << "bufferize: " << data << std::endl;
	this->_partial_data += data;
}

void	Client::setPartialdata(std::string const & data)
{
	this->_partial_data = data;
}

void	Client::set_fd(int fd)
{
	this->_fd = fd;
}

void	Client::set_isOperator(bool boolean)
{
	this->_isOperator = boolean;
}

void	Client::set_isRegistred(bool boolean)
{
	this->_isRegistred = boolean;
}

void	Client::set_hasNickname(bool boolean)
{
	this->_hasNickname = boolean;
}

void	Client::set_Hasclientname(bool boolean)
{
	this->_hasclientname = boolean;
}

void	Client::set_hasPwd(bool boolean)
{
	this->_hasPwd = boolean;
}

// Ajoute un canal à la liste des canaux auxquels le client est inscrit
void Client::addChannel(Channel *channel)
{
    this->_channels.push_back(channel);
}

// Supprime un canal de la liste des canaux du client en fonction de son nom
// Retourne true si le canal a été trouvé et supprimé, false sinon
bool Client::remove_channel(std::string const & channel_name)
{
    for (std::vector<Channel*>::iterator it = this->_channels.begin(); it != this->_channels.end(); ++it)
    {
        if ((*it)->getChannelname() == channel_name) // Vérifie si le canal correspond
        {
            this->_channels.erase(it); // Supprime le canal de la liste du client
            return (true);
        }
    }
    std::cout << "This channel : " << channel_name << " doesn't exist, can't remove it" << std::endl;
    return (false);
}

// Analyse un buffer contenant des commandes IRC et les découpe en paires (commande, arguments)
// Chaque commande est séparée par "\r\n"
std::vector<std::pair<std::string, std::string> > Client::splitBuffer(std::string const & buffer)
{
    std::vector<std::pair<std::string, std::string> > result;
    size_t start = 0;
    size_t end = buffer.find("\r\n"); // Recherche de la première fin de ligne

    while (end != std::string::npos) // Tant qu'on trouve des lignes
    {
        std::string line = buffer.substr(start, end - start); // Récupère la ligne complète
        size_t pos = line.find(" "); // Recherche la séparation entre commande et arguments
        
        if (pos != std::string::npos) // Si des arguments existent
        {
            std::string command = line.substr(0, pos); // Extraire la commande
            std::string args = line.substr(pos + 1);   // Extraire les arguments
            result.push_back(make_pair(command, args));
        }
        else
        {
            result.push_back(make_pair(line, "")); // Si pas d'arguments, enregistrer la commande seule
        }
        
        start = end + 2; // Passer à la ligne suivante (en ignorant "\r\n")
        end = buffer.find("\r\n", start); // Chercher la fin de la ligne suivante
    }
    return result;
}
