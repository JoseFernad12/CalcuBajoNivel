; Input capacity is MAX_ENTRADA characters plus the null terminator.
; Return EAX=1 when accepted; rejected input leaves the buffer unchanged.
; Sin estado decimal oculto: borrar y AC siempre permiten reintroducirlo.
proc AgregarEntrada uses ebx esi edi, texto,caracter
    mov esi,[texto]
    xor ebx,ebx
.longitud:
    cmp byte [esi+ebx],0
    je .clasificar
    inc ebx
    cmp ebx,MAX_ENTRADA+1
    jb .longitud
    jmp .rechazar
.clasificar:
    mov edx,[caracter]
    cmp dl,'0'
    jb .no_digito
    cmp dl,'9'
    jbe .digito
.no_digito:
    cmp dl,'.'
    je .decimal
    cmp dl,'%'
    je .porcentaje
    cmp dl,'+'
    je .operador
    cmp dl,'-'
    je .operador
    cmp dl,'X'
    je .operador
    cmp dl,'/'
    je .operador
    jmp .rechazar
.digito:
    test ebx,ebx
    jz .anexar
    cmp byte [esi+ebx-1],'%'
    je .rechazar
    ; Limitar a 2 decimales por numero: buscar el '.' del numero actual
    ; (se detiene en el operador binario o al inicio del buffer).
    mov ecx,ebx
    dec ecx
.dec_scan:
    cmp ecx,0
    jl .dec_no_dot
    mov al,[esi+ecx]
    cmp al,'.'
    je .dec_found
    cmp al,'+'
    je .dec_no_dot
    cmp al,'-'
    je .dec_no_dot
    cmp al,'X'
    je .dec_no_dot
    cmp al,'/'
    je .dec_no_dot
    cmp al,'%'
    je .dec_no_dot
    dec ecx
    jmp .dec_scan
.dec_found:
    ; ecx = indice del '.', digitos tras el = ebx - ecx - 1
    mov eax,ebx
    sub eax,ecx
    dec eax
    cmp eax,2
    jae .rechazar
.dec_no_dot:
    ; Evitar 0002; conservar ceros despues del separador.
    cmp byte [esi+ebx-1],'0'
    jne .anexar
    cmp ebx,1
    je .reemplazar
    mov al,[esi+ebx-2]
    cmp al,'+'
    je .reemplazar
    cmp al,'-'
    je .reemplazar
    cmp al,'X'
    je .reemplazar
    cmp al,'/'
    je .reemplazar
    jmp .anexar
.decimal:
    ; A decimal point must leave room for at least one following digit.
    cmp ebx,MAX_ENTRADA-1
    jae .rechazar
    ; Un solo punto decimal por numero.
    xor ecx,ecx
    xor edi,edi
.scan_decimal:
    cmp ecx,ebx
    je .fin_scan
    mov al,[esi+ecx]
    cmp al,'.'
    je .separador
    cmp al,'+'
    je .nuevo_numero
    cmp al,'-'
    je .nuevo_numero
    cmp al,'X'
    je .nuevo_numero
    cmp al,'/'
    jne .siguiente
.nuevo_numero:
    xor edi,edi
    jmp .siguiente
.separador:
    cmp al,dl
    jne .rechazar
    mov edi,1
.siguiente:
    inc ecx
    jmp .scan_decimal
.fin_scan:
    test edi,edi
    jnz .rechazar
    test ebx,ebx
    jz .cero_decimal
    mov al,[esi+ebx-1]
    cmp al,'%'
    je .rechazar
    cmp al,'0'
    jb .cero_decimal
    cmp al,'9'
    jbe .anexar
.cero_decimal:
    ; Insert "0." atomically and reserve space for its fractional digit.
    cmp ebx,MAX_ENTRADA-3
    ja .rechazar
    mov byte [esi+ebx],'0'
    inc ebx
    jmp .anexar
.porcentaje:
    ; Se reserva la ultima posicion del buffer para el terminador.
    cmp ebx,MAX_ENTRADA-1
    jae .rechazar
    test ebx,ebx
    jz .rechazar
    mov al,[esi+ebx-1]
    cmp al,'%'
    jne .porcentaje_digito
    ; Ya hay un %: permitir un segundo % como maximo.
    cmp ebx,2
    jb .anexar                  ; "X%" -> cabe un segundo %
    cmp byte [esi+ebx-2],'%'
    je .rechazar                ; "%%" ya presente -> rechazar el tercero
    jmp .anexar
.porcentaje_digito:
    cmp al,'0'
    jb .rechazar
    cmp al,'9'
    ja .rechazar
    jmp .anexar
.operador:
    test ebx,ebx
    jz .operador_inicial
    cmp byte [esi+ebx-1],'.'
    je .rechazar

    ; Clasificar la cola: operador pendiente, signo unario o numero completo.
    mov al,[esi+ebx-1]
    cmp al,'+'
    je .operador_pendiente
    cmp al,'X'
    je .operador_pendiente
    cmp al,'/'
    je .operador_pendiente
    cmp al,'-'
    jne .operando_completo

    ; La cola es '-': binario si sigue a digito/%, unario si sigue a operador.
    cmp ebx,1
    je .rechazar                  ; "-" inicial solo: no hay operador anterior
    mov al,[esi+ebx-2]
    cmp al,'+'
    je .signo_unario
    cmp al,'-'
    je .signo_unario
    cmp al,'X'
    je .signo_unario
    cmp al,'/'
    je .signo_unario
    jmp .operador_pendiente       ; "5-" es un operador binario pendiente
.operador_inicial:
    cmp dl,'-'
    jne .rechazar
    jmp .anexar
.operador_pendiente:
    cmp dl,'-'
    je .anexar_operador           ; "5+" + "-" -> "5+-"
    jmp .reemplazar               ; reemplaza el operador pendiente
.signo_unario:
    ; Cola "... op -" (por ejemplo "5+-"): no se admite otro '-' unario.
    cmp dl,'-'
    je .rechazar
    ; Reemplaza el operador anterior y elimina el '-' unario pendiente.
    mov [esi+ebx-2],dl
    mov byte [esi+ebx-1],0
    jmp .aceptar
.operando_completo:
    ; Solo un digito o '%' pueden preceder a un operador nuevo.
    cmp al,'%'
    je .anexar_operador
    cmp al,'0'
    jb .rechazar
    cmp al,'9'
    ja .rechazar
    jmp .anexar_operador
.reemplazar:
    mov [esi+ebx-1],dl
    jmp .aceptar
.anexar_operador:
    ; Deja lugar para al menos un digito despues del operador.
    cmp ebx,MAX_ENTRADA-1
    jae .rechazar
.anexar:
    cmp ebx,MAX_ENTRADA
    jae .rechazar
    mov [esi+ebx],dl
    mov byte [esi+ebx+1],0
.aceptar:
    mov eax,1
    ret
.rechazar:
    xor eax,eax
    ret
endp
