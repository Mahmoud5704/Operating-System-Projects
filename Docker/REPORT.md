to make img for each:
    docker build -t mahmoudcce28/lab-db ./db
    docker build -t mahmoudcce28/lab-backend ./backend
    docker build -t mahmoudcce28/lab-frontend ./frontend

now, login then push:
    docker login
    docker push mahmoudcce28/lab-db
    docker push mahmoudcce28/lab-backend
    docker push mahmoudcce28/lab-frontend

then we can now use compose file with this line:
    docker compose down -v       
    docker compose up --build

local host:
    http://localhost:5173/

the links for each:
    https://hub.docker.com/r/mahmoudcce28/lab-db
    https://hub.docker.com/r/mahmoudcce28/lab-backend
    https://hub.docker.com/r/mahmoudcce28/lab-frontend