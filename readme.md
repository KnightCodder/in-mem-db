when the server starts it uses snapshot and aof to get to the latest stage, then it sets up listening socket, after than it sets up two epoll instances one for receiving and one for sending. then it creates four threads first thread to accept new connection, second thread to receive and parse input from those connections by using input epoll instance, third thread to do task on those input and generate response, fourth thread to send those responses to appropriate connections.

# Serialization format
keys: first 8 bytes represents size of key, the following bytes are string.

value:
    first 1 byte tells the type
        0:string
        1:list
        2:set
        3:hash
        4:zset
    if string, 8bytes for size , rest for data
    for other types first 8 bytes for length, then next for how strings work.

data is stored, starting key then value then key then value.

# Request Parsing
## State Transition Table
    0:*
    1:array length
    2:\n
    3:$
    4:string length
    5:\n
    6:string
    7:\r
    8:\n

    8 to 0 or 3  , depending on whether if have read entire request or just a string