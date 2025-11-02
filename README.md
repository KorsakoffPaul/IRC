# ft_irc

Main notion of ft_irc: sockets

Sockets act mainly as would a file descriptor, a socket is an endpoint that enables two processes to communicate with each other, either on the same machine or across a network. It acts as an interface between the application layer and the transport layer of the networking stack.

Within the ServerInit() function, the port is set to any valid given port number between 0 and 65535. The reason for this range is that in TCP and UDP, a port number is represented by a 16-bit unsigned integer, and there are three types of ports.
     
``` Ports 0 to 1023 are reserved for specific services and protocols, such as HTTP (port 80), FTP (port 21), and SSH (port 22). They require administrative privileges to use.```

```Ports numbered 1024 to 49151 can be registered for specific purposes and are used by non-standard applications and services.```

```Dynamic or private ports (49152 to 65535) are used by client applications for outgoing connections. These ports are dynamically allocated by the operating system to clients when they initiate outgoing connections.```



IRSSI:	```	http://sdz.tdct.org/sdz/irssi-le-client-irc-du-futur.html
			https://irssi.org/New-users/
			https://medium.com/@afatir.ahmedfatir/small-irc-server-ft-irc-42-network-7cee848de6f9
		```