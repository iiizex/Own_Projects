FROM php:8.4-apache

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends libonig-dev msmtp \
    && docker-php-ext-install pdo_mysql mbstring \
    && rm -rf /var/lib/apt/lists/* \
    && printf '%s\n' 'account default' 'host mailpit' 'port 1025' 'from zerotrust@example.test' > /etc/msmtprc \
    && printf '%s\n' 'sendmail_path = "/usr/bin/msmtp -t"' > "$PHP_INI_DIR/conf.d/mailpit.ini"

COPY docker/apache.conf /etc/apache2/conf-enabled/zerotrust.conf

WORKDIR /var/www/html

COPY assets/ assets/
COPY audit/ audit/
COPY auth/ auth/
COPY config/ config/
COPY database/ database/
COPY includes/ includes/
COPY security/ security/
