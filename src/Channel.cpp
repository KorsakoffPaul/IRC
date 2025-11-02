/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Channel.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: uboudigu <uboudigu@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/11/04 14:36:55 by uboudigu          #+#    #+#             */
/*   Updated: 2024/12/10 18:08:31 by uboudigu         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../include/Channel.hpp"

Channel::Channel(std::string name, int fd): _channel_name(name), _topic(""),
		_pwd_channel(""), _fd_creator(fd), _is_invite_only(false), _isTopicSet(false),
		_isTopicProtected(false), _isChannelLocked(false), _hasclientLimit(false), _limit(0),
		_maxclientNb(1), _bot(false)
{
	(void)_fd_creator;
}

Channel::~Channel()
{}

std::string Channel::getChannelname() const
{
	return (this->_channel_name);
}

std::string Channel::getTopic() const
{
	return (this->_topic);
}

std::string	Channel::getChannelPwd() const
{
	return (this->_pwd_channel);
}

std::vector<int>	Channel::getclient() const
{
	return (this->_fd_clients);
}

std::vector<int>	Channel::getOperators() const
{
	return (this->_fd_operators);
}

bool	Channel::isInviteOnly() const
{
	return (this->_is_invite_only);
}

bool	Channel::isTopicSet() const
{
	return (this->_isTopicSet);
}

bool	Channel::isTopicProtected() const
{
	return (this->_isTopicProtected);
}

bool	Channel::isChannelLocked() const
{
	return (this->_isChannelLocked);
}

bool	Channel::hasclientLimit() const
{
	return (this->_hasclientLimit);
}

int	Channel::getMaxclientnb() const
{
	return (this->_maxclientNb);
}

int Channel::getNbclients() const
{
	return(this->_limit);
}


/////////////////////////////////////////////////



void	Channel::setChannelName(std::string name)
{
	this->_channel_name = name;
}

void	Channel::setTopic(std::string topic)
{
	this->_topic = topic;
	this->_isTopicSet = true;
}

void	Channel::setProtectedTopic(bool boolean)
{
	this->_isTopicProtected = boolean;
}


void	Channel::unsetTopic()
{
	this->_isTopicSet = false;
	this->_topic = "";
}

void	Channel::setChannelPwd(std::string const & pwd_channel)
{
	this->_pwd_channel = pwd_channel;
}

void	Channel::setInviteOnly(bool boolean)
{
	this->_is_invite_only = boolean;
	if (boolean == false)
		this->_fd_invited.clear();
}

void	Channel::setMaxclientNb(int nb_max_clients)
{
	this->_maxclientNb = nb_max_clients;
}

void	Channel::setHasclientLimit(bool boolean)
{
	this->_hasclientLimit = boolean;
}

void	Channel::setChannelHasPwd(bool boolean)
{
	this->_isChannelLocked = boolean;
}

///////////////////////////////////////////////////////////////

// Vérifie si un client (identifié par son fd) est dans la liste des clients du canal
bool Channel::is_client(int fd_client)
{
    for (std::vector<int>::iterator it = this->_fd_clients.begin(); it != this->_fd_clients.end(); it++)
    {
        if (*it == fd_client)
            return (true);
    }
    return (false);
}

// Vérifie si un client est un opérateur du canal
bool Channel::is_operator(int fd_client)
{
    if (fd_client == -1) // Vérification d'une valeur invalide
        return (false);
    
    for (std::vector<int>::iterator it = this->_fd_operators.begin(); it != this->_fd_operators.end(); it++)
    {
        if (*it == fd_client)
            return (true);
    }
    return (false);
}

// Vérifie si un client a été invité au canal
bool Channel::is_invited(int fd_client)
{
    for (std::vector<int>::iterator it = this->_fd_invited.begin(); it != this->_fd_invited.end(); it++)
    {
        if (*it == fd_client)
            return (true);
    }
    return (false);    
}

// Envoie un message à tous les clients du canal sauf à l'expéditeur
void Channel::broadcast(std::string message, int fd_sender)
{
    if (message.size() > 510) // Limite définie par le protocole IRC
        message = message.substr(0, 510);
    message += "\r\n";
    
    for (std::vector<int>::iterator it = this->_fd_clients.begin(); it != this->_fd_clients.end(); it++)
    {
        if (fd_sender == -1 || *it != fd_sender) // Envoie à tous sauf à l'expéditeur
            send(*it, message.c_str(), message.size(), 0);
    }
    message.clear();
}

// Ajoute un client au canal et le définit comme opérateur si c'est le premier client
void Channel::addClient(int fd_client)
{
    if (this->_fd_clients.empty()) // Premier client = opérateur
        this->_fd_operators.push_back(fd_client);
    
    this->_fd_clients.push_back(fd_client);
}

// Expulse un client du canal (et le retire aussi des opérateurs s'il en faisait partie)
void Channel::kickClient(int fd_client)
{
    for (std::vector<int>::iterator it = this->_fd_clients.begin(); it != this->_fd_clients.end(); it++)
    {
        if (*it == fd_client)
        {
            this->_fd_clients.erase(it);
            break;
        }
    }
    if (is_operator(fd_client))
    {
        for (std::vector<int>::iterator it = this->_fd_operators.begin(); it != this->_fd_operators.end(); it++)
        {
            if (*it == fd_client)
            {
                this->_fd_operators.erase(it);
                break;
            }
        }
    }
}

// Invite un client à rejoindre le canal
void Channel::inviteClient(int fd_client)
{
    if (!is_invited(fd_client)) // Ajoute le client s'il n'est pas déjà invité
        this->_fd_invited.push_back(fd_client);
}

// Permet à un client de quitter le canal (et le supprime des listes d'opérateurs et d'invités)
void Channel::part(int fd_client)
{
    this->_fd_clients.erase(find(this->_fd_clients.begin(), this->_fd_clients.end(), fd_client));
    
    if (is_operator(fd_client))
        this->_fd_operators.erase(find(this->_fd_operators.begin(), this->_fd_operators.end(), fd_client));
    
    if (is_invited(fd_client))
        this->_fd_invited.erase(find(this->_fd_invited.begin(), this->_fd_invited.end(), fd_client));
}

// Ajoute un client en tant qu'opérateur du canal
void Channel::add_operator_client(int fd_client)
{
    if (!is_operator(fd_client)) // Vérifie s'il est déjà opérateur avant de l'ajouter
        this->_fd_operators.push_back(fd_client);
}

// Retire un client de la liste des opérateurs du canal
void Channel::del_operator_client(int fd_client)
{
    this->_fd_operators.erase(find(this->_fd_operators.begin(), this->_fd_operators.end(), fd_client));
}

// Augmente la limite du nombre de clients pouvant rejoindre le canal
void Channel::incrementLimit()
{
    this->_limit++;
}

bool Channel::hasBot() const
{
    return (this->_bot);
}

bool Channel::TRIGGER_bot(std::string message)
{
    // Liste des mots à rechercher
    std::string motsArray[] = {"quoi", "coua", "kwa", "koua", "coi", "quoa"};
    std::vector<std::string> mots(motsArray, motsArray + 6);

    // Convertir le message en minuscules
    std::transform(message.begin(), message.end(), message.begin(), ::tolower);

    // Rechercher les mots dans le message
    for (std::size_t i = 0; i < mots.size(); ++i) 
    {
        if (message.find(mots[i]) != std::string::npos)
        {
            return true; // Retourner true dès qu'un mot est trouvé
        }
    }

    return false; // Aucun mot trouvé
}

std::string Channel::trim(const std::string& str)
{
    std::string result = str;
    
    // Supprimer les espaces en début de chaîne
    result.erase(result.begin(), std::find_if(result.begin(), result.end(), std::not1(std::ptr_fun<int, int>(std::isspace))));
    
    // Supprimer les espaces en fin de chaîne
    result.erase(std::find_if(result.rbegin(), result.rend(), std::not1(std::ptr_fun<int, int>(std::isspace))).base(), result.end());
    
    return result;
}

int Channel::is_ADDRM(std::string message) {
    // Nettoyage des espaces superflus
    std::string trimmedMessage = trim(message);

    if (trimmedMessage == "#addbot") {
        return 1;
    }
    if (trimmedMessage == "#rmbot") {
        return 2;
    }
    return 0;
}

void Channel::ADDRM_bot(std::string message, std::string nickname, int sender_fd, std::string &target)
{
    int result = is_ADDRM(message);

    if (result == 0)
        return;
    if (result == 1) 
    { // Ajout du bot
        if (_bot == 0)
        {
            _bot = 1;
            std::cout << "Bot ajoute au canal par " << nickname << std::endl;
            broadcast_bot(BOTMSG(target, "Bot ajoute au canal par " + nickname));
        }
        else
        {
            std::cout << "Le bot est déjà actif." << std::endl;
            error_bot(ERRORMSG(target, "Le bot est déjà actif."), sender_fd);
        }
    }
    else if (result == 2)
    { // Suppression du bot
        if (_bot == 0)
        {
            std::cout << "Le bot n'est pas actif." << std::endl;
            error_bot(ERRORMSG(target, "Le bot n'est pas actif."), sender_fd);
        }
        else
        {
            _bot = 0;
            std::cout << "Bot supprime du canal par " << nickname << std::endl;
            broadcast_bot(BOTMSG(target, "Bot supprime du canal par " + nickname));
        }
    }
}

void Channel::broadcast_bot(std::string message)
{
    if (message.size() > 510)
        message = message.substr(0, 510);
    message += "\r\n";
    
    for (std::vector<int>::iterator it = this->_fd_clients.begin(); it != this->_fd_clients.end(); it++)
    {
        send(*it, message.c_str(), message.size(), 0);
    }
    message.clear();
}

void Channel::error_bot(std::string message, int sender_fd)
{
    if (message.size() > 510)
        message = message.substr(0, 510);
    message += "\r\n";
    
    for (std::vector<int>::iterator it = this->_fd_clients.begin(); it != this->_fd_clients.end(); it++)
    {
        if (*it == sender_fd) // Envoie uniquement à l'expéditeur
            send(*it, message.c_str(), message.size(), 0);
    }
    message.clear();
}