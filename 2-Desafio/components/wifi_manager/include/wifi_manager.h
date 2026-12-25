#pragma once

#include <stdbool.h> 

typedef void (*wifi_connected_callback_t)(void);

/**
 * @brief Inicializa o Wi-Fi e conecta à rede.
 *
 * A rede e a senha são configuradas no menuconfig. A NVS já deve estar iniciada.
 *
 * @param cb Callback que será chamado quando a conexão for estabelecida.
 */
void wifi_manager_init(wifi_connected_callback_t cb);

/**
 * @brief Verifica se está conectado ao Wi-Fi.
 *
 * @return true se conectado, false se não conectado.
 */
bool wifi_manager_is_connected(void);
