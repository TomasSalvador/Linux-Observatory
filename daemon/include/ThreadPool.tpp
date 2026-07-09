#include <stdexcept>

#include "ThreadPool.hpp"

/**
 * template<typename F, typename... Args> : template para os parametros da funçao, F é a funçao/lambda e Args sao os parametros de F, '...' porque pode ser qualquer nº de args, zero ou mais.
 * 
 * auto ... -> std::future<std::invoke_result_t<F, Args...>> : isto é tudo o tipo de retorno. Isto é puramente pela astetica. Para ter o nome da funçao mais legivel.
 * Acho que a unica razao para ter de fazer isto é se o tipo de retorno depender dos parametros da funçao, que está fora do scope do sitio normal do tipo de retorno.
 * Os tipos a serem realmente usados sao resolvidos em tempo de compilaçao. O compilador cria uma versao da funçao para cada tipo de parametros usados na app.
 * 
 * F&& f, Args&&... args : && para poder ser de qualquer tipo de valor, lvalue ou rvalue. Assim se for uma funçao lamba (rvalue) simplesmente faz um 'move' para o 
 * param f em vez de estar a criar uma funçao e copiar o valor para f. Se for uma funçao, faz a copia, porque tem de ser.
 */
template<typename F, typename... Args>
auto ThreadPool::submit_task(F&& f, Args&&... args) -> std::future<std::invoke_result_t<F, Args...>> {
    // Isto é para nao ter de estar a escrever sempre 'std::invoke_result_t<F, Args...>'. 
    // Isto é igual ao 'using std::string' mas aqui especifico o nome que lhe quero dar, neste caso 'return_type'.
    using return_type = std::invoke_result_t<F, Args...>; 

    /**
     * std::packaged_task<return_type()> : é um wrapper para callables (funçoes, lambdas, etc) para poderem ser chamadas assincronamente e retornar um future
     * para obter o retorno do callable. Aqui passo o tipo de retorno, como 'return_type()', que satisfaz o tipo Callable. O '()' sao os params do callable.
     * Neste caso nao passo nada, porque tasks_ (onde as tasks a executar sao guardadas) é do tipo function<void()> (funçoes sem params) para poder receber
     * qualquer tipo de funçao. O 'std::bind(std::forward<F>(f), std::forward<Args>(args)...)' retorna um callable sem params com base na funçao f(que retorna 
     * return_type) e com os params args, cumprindo o tipo passado ao packaged_task.
     * 
     * 
     * std::forward<F>(f), std::forward<Args>(args)... : faz o que os && nos params da funçao fazem, passa o valor exatamente como foi passado, quer seja lvalue
     * ou rvalue.
     * 
     * std::bind(std::forward<F>(f), std::forward<Args>(args)...) : associa os params args à funçao f e cria um novo callable sem params mas com aqueles args. 
     * Assim o callable passa a ser uma funçao sem params, que é o tipo dos elementos de tasks_.
     * 
     * std::make_shared : Como o retorno de packaged_task é move-only (nao pode ser copiado), o make_shared aloca espaço no heap para o retorno de packaged_task,
     * sendo agora possivel copia lo, que para guardar em tasks_ é necessario (por ser do tipo std::function<void()>). O shared_ptr retornado aponta para onde 
     * o pacckaged_task está alocado no heap e quantas referencias têm (quantas vezes foi copiado).
     */
    auto task = std::make_shared<std::packaged_task<return_type()>>(
        std::bind(std::forward<F>(f), std::forward<Args>(args)...)
    );

    std::future<return_type> future = task->get_future();
    {
        std::lock_guard<std::mutex> lock(queue_mutex_);
        if (stop_)
        {
            throw std::runtime_error("Cannot submit a task to a stopped ThreadPool");
        }
        /**
         * [task] : define as variaveis do scope atual que o lambda pode usar. neste caso vai criar uma copia de task para poder usa lo.
         * () : os params do lambda, vazio.
         * { (*task)(); } : o corpo da funçao lambda, vao chamar o packages_task que está para onde task aponta.
         */
        tasks_.push([task]() { (*task)(); } );
    }

    condition_.notify_one();
    return future;
}