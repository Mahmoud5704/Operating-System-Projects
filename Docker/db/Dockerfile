# 1- Pull the official mysql:8.0 image from Docker Hub
# 2- Run the container in a way that automatically executes the provided init.sql script upon startup to create the users table.
# 3- to resolve error we use Using mysql_native_password,bec backend fail to log in to mysql 8 (caching_sha2_password error)

FROM mysql:8.0                           
COPY init.sql /docker-entrypoint-initdb.d/ 
CMD ["--default-authentication-plugin=mysql_native_password"] 