const inputBusca = document.getElementById("titulo");

function filtrarLivros() {
  const termoDigitado = inputBusca.value.trim().toLowerCase();
  const livros = document.querySelectorAll(".livro");

  livros.forEach((livro) => {
    const titulo = livro.querySelector("h3").textContent.toLowerCase();
    livro.hidden = !titulo.includes(termoDigitado);
  });
}

if (inputBusca) {
  inputBusca.addEventListener("input", filtrarLivros);
}

const paginasIndisponiveis = document.querySelectorAll(".pagina-indisponivel");

paginasIndisponiveis.forEach((link) => {
  link.addEventListener("click", (evento) => {
    evento.preventDefault();
    alert("Essa página ainda não foi criada.");
  });
});
